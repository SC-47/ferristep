#include "runner.h"

#include <QClipboard>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QStandardPaths>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <signal.h>

namespace {

// QTextDocument uses one position for a CRLF pair. Keep the original offsets
// for clipboard selections and use document offsets only for styling.
qsizetype originalPosition(const QString &text, qsizetype position) {
    for (qsizetype cr = text.indexOf("\r\n"); cr >= 0 && cr < position; cr = text.indexOf("\r\n", cr + 2))
        ++position;
    return position;
}

QString findTool(const QString &name) {
    const auto rustupTool = QStandardPaths::findExecutable(name, {QDir::homePath() + "/.cargo/bin"});
    return rustupTool.isEmpty() ? QStandardPaths::findExecutable(name) : rustupTool;
}

QProcessEnvironment toolEnvironment(const QString &cargo, const QString &compiler) {
    auto environment = QProcessEnvironment::systemEnvironment();
    const auto separator = QDir::listSeparator();
    auto paths = environment.contains("PATH")
        ? environment.value("PATH").split(separator) : QStringList{};
    for (const auto &tool : {cargo, compiler}) {
        if (tool.isEmpty())
            continue;
        const auto directory = QFileInfo(tool).absolutePath();
        if (!paths.contains(directory))
            paths.prepend(directory);
    }
    environment.insert("PATH", paths.join(separator));
    return environment;
}

} // namespace

Runner::Runner(QObject *parent) : QObject(parent) {
    m_compiler = findTool("rustc");
    m_cargo = findTool("cargo");
    m_timeout.setSingleShot(true);
    connect(&m_timeout, &QTimer::timeout, this, [this] {
        m_timedOut = true;
        killProcess();
    });
    m_process.setProcessChannelMode(QProcess::MergedChannels);
    connect(&m_process, &QProcess::readyRead, this, [this] {
        if (m_usingCargo && m_cargoMode == CargoMode::Window) {
            m_output += m_outputDecoder(m_process.readAll());
            emit outputChanged();
        }
    });
    connect(&m_process, &QProcess::finished, this, &Runner::finished);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_output += m_process.errorString();
            finish("error");
        }
    });
}

Runner::~Runner() {
    if (m_process.state() != QProcess::NotRunning) {
        m_process.disconnect(this);
        killProcess();
        m_process.waitForFinished();
    }
}

void Runner::stop() {
    if (busy()) {
        m_timeout.stop();
        m_stopped = true;
        killProcess();
    }
}

void Runner::killProcess() {
    if (m_usingCargo && m_process.processId() > 0)
        ::kill(-m_process.processId(), SIGKILL);
    m_process.kill();
}

QVariantList Runner::guide() const {
    QVariantList guide;
    for (const auto &item : m_diagnostics.guide)
        guide.append(QVariantMap{{"kind", item.kind}, {"values", item.values}});
    return guide;
}

void Runner::styleOutput(QQuickTextDocument *quickDocument, const QColor &warning, const QColor &error) const {
    auto *document = quickDocument->textDocument();
    QTextCursor cursor(document);
    cursor.beginEditBlock();
    for (qsizetype i = 0; i < m_diagnostics.blocks.size(); ++i) {
        const auto &block = m_diagnostics.blocks.at(i);
        const int start = block.start - QStringView(m_output).first(block.start).count(u"\r\n");
        cursor.setPosition(start);
        auto paragraph = cursor.blockFormat();
        paragraph.setTopMargin(start > 0 ? 8 : 0);
        cursor.setBlockFormat(paragraph);

        QColor color;
        if (block.kind == "warning" || block.kind == "warningSummary")
            color = warning;
        else if (block.kind == "error" || block.kind == "panic")
            color = error;
        if (color.isValid()) {
            const qsizetype end = i + 1 < m_diagnostics.blocks.size()
                ? m_diagnostics.blocks.at(i + 1).start : m_output.size();
            cursor.setPosition(end - QStringView(m_output).first(end).count(u"\r\n"), QTextCursor::KeepAnchor);
            QTextCharFormat format;
            format.setForeground(color);
            cursor.mergeCharFormat(format);
        }
    }
    cursor.endEditBlock();
}

void Runner::copyOutput(int selectionStart, int selectionEnd) const {
    const auto start = originalPosition(m_output, selectionStart);
    const auto end = originalPosition(m_output, selectionEnd);
    if (end > start)
        QGuiApplication::clipboard()->setText(m_output.mid(start, end - start));
}

void Runner::prepare(int lesson, int page, bool expectedFailure, qsizetype readerLines) {
    m_lesson = lesson;
    m_page = page;
    m_expectedFailure = expectedFailure;
    m_readerLines = readerLines;
    m_timedOut = false;
    m_stopped = false;
    m_output.clear();
    m_outputDecoder.resetState();
    m_diagnostics = {};
    m_compilerLength = 0;
}

void Runner::start(int lesson, int page, const QString &code, bool expectedFailure, qsizetype readerLines) {
    if (busy() || !available() || code.isEmpty())
        return;
    prepare(lesson, page, expectedFailure, readerLines);
    m_usingCargo = false;
    m_process.setUnixProcessParameters(QProcess::UnixProcessFlags{});
    m_process.setProcessEnvironment(toolEnvironment(m_cargo, m_compiler));
    m_dir = std::make_unique<QTemporaryDir>();
    if (!m_dir->isValid()) {
        m_output = m_dir->errorString();
        finish("error");
        return;
    }
    QFile file(m_dir->filePath("main.rs"));
    const auto bytes = code.toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.flush()) {
        m_output = file.errorString();
        finish("error");
        return;
    }
    file.close();
    m_locker = std::make_unique<QEventLoopLocker>();
    m_status = "compile";
    m_process.setWorkingDirectory(m_dir->path());
    m_timeout.start(45000);
    m_process.start(m_compiler, {"--edition=2021", "--color=never", "main.rs", "-o", "example"});
    emit outputChanged();
    emit changed();
}

void Runner::startCargo(int lesson, int page, const QString &key, const QString &cache,
                        const ProjectFiles &files, CargoMode mode, bool expectedFailure, bool offline) {
    if (busy() || !cargoAvailable())
        return;
    prepare(lesson, page, expectedFailure, -1);
    m_usingCargo = true;
    m_cargoMode = mode;

    // Reuse a project and its lockfile for identical inputs, even across app
    // windows. Changed inputs get a clean directory; build artifacts are shared.
    QCryptographicHash hash(QCryptographicHash::Sha256);
    for (const auto &file : files) {
        const auto bytes = file.text.toUtf8();
        hash.addData(file.path.toUtf8());
        hash.addData(":");
        hash.addData(QByteArray::number(bytes.size()));
        hash.addData(":");
        hash.addData(bytes);
    }
    const QDir root(cache);
    const QString directory = root.filePath("projects/" + key + "/" + QString::fromLatin1(hash.result().toHex()));
    if (!QDir().mkpath(directory)) {
        m_output = directory;
        finish("error");
        return;
    }
    m_projectLock = std::make_unique<QLockFile>(directory + "/.ferristep.lock");
    m_projectLock->setStaleLockTime(0);
    if (!m_projectLock->tryLock()) {
        if (m_projectLock->error() == QLockFile::LockFailedError) {
            finish("projectBusy");
        } else {
            m_output = directory;
            finish("error");
        }
        return;
    }
    if (!writeProject(directory, files, m_output)) {
        finish("error");
        return;
    }

    auto environment = toolEnvironment(m_cargo, m_compiler);
    environment.insert("CARGO_TARGET_DIR", root.absoluteFilePath("target"));
    m_process.setProcessEnvironment(environment);
    m_process.setUnixProcessParameters(QProcess::UnixProcessFlag::CreateNewSession);
    m_process.setWorkingDirectory(directory);
    QStringList arguments{mode == CargoMode::Build ? "build" : mode == CargoMode::Test ? "test" : "run",
                          "--color", "never"};
    if (offline)
        arguments << "--offline";
    m_locker = std::make_unique<QEventLoopLocker>();
    m_status = "run";
    if (mode != CargoMode::Window)
        m_timeout.start(120000);
    m_process.start(m_cargo, arguments);
    emit outputChanged();
    emit changed();
}

void Runner::finished(int exitCode, QProcess::ExitStatus exitStatus) {
    m_output += m_outputDecoder(m_process.readAll());
    if (m_status == "compile")
        m_compilerLength = m_output.size();
    if (m_stopped) {
        finish("stopped");
    } else if (m_timedOut) {
        finish("timeout");
    } else if (exitStatus != QProcess::NormalExit) {
        finish("error");
    } else if (m_usingCargo) {
        const auto compiler = QStringView(m_output).first(cargoCompilerLength(m_output));
        if (exitCode != 0 && cargoDownloadFailed(compiler))
            finish("cargoDownload");
        else if (m_expectedFailure) {
            const bool compiled = exitCode == 0 || compiler.size() < m_output.size();
            finish(compiled ? "unexpected" : cargoRejected(compiler) ? "rejected" : "error");
        } else {
            finish(exitCode == 0 ? "done" : "error");
        }
    } else if (m_status == "compile" && m_expectedFailure) {
        // A missing linker or toolchain should not look like a successful lesson.
        const bool diagnostic = m_output.contains("error[E");
        finish(exitCode != 0 && diagnostic ? "rejected" : exitCode == 0 ? "unexpected" : "error");
    } else if (exitCode != 0) {
        finish("error");
    } else if (m_status == "compile") {
        m_status = "run";
        m_diagnostics = analyzeOutput(m_output, m_compilerLength, m_status, m_readerLines);
        m_timeout.start(10000);
        m_process.start(m_dir->filePath("example"), {});
        emit outputChanged();
        emit changed();
    } else {
        finish("done");
    }
}

void Runner::finish(const QString &status) {
    m_timeout.stop();
    m_status = status;
    m_diagnostics = m_usingCargo ? analyzeCargoOutput(m_output, status, m_cargoMode == CargoMode::Test)
                                 : analyzeOutput(m_output, m_compilerLength, m_status, m_readerLines);
    m_projectLock.reset();
    m_dir.reset();
    emit outputChanged();
    emit changed();
    m_locker.reset();
}
