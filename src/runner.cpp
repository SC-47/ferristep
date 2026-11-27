#include "runner.h"

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QStandardPaths>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

namespace {

// QTextDocument uses one position for a CRLF pair. Keep the original offsets
// for clipboard selections and use document offsets only for styling.
qsizetype originalPosition(const QString &text, qsizetype position) {
    for (qsizetype cr = text.indexOf("\r\n"); cr >= 0 && cr < position; cr = text.indexOf("\r\n", cr + 2))
        ++position;
    return position;
}

} // namespace

Runner::Runner(QObject *parent) : QObject(parent) {
    m_compiler = QStandardPaths::findExecutable("rustc", {QDir::homePath() + "/.cargo/bin"});
    if (m_compiler.isEmpty())
        m_compiler = QStandardPaths::findExecutable("rustc");
    m_timeout.setSingleShot(true);
    connect(&m_timeout, &QTimer::timeout, this, [this] {
        m_timedOut = true;
        m_process.kill();
    });
    m_process.setProcessChannelMode(QProcess::MergedChannels);
    connect(&m_process, &QProcess::finished, this, &Runner::finished);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_output += m_process.errorString();
            finish("error");
        }
    });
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

void Runner::start(int lesson, int page, const QString &code, bool expectedFailure, qsizetype readerLines) {
    if (busy() || !available() || code.isEmpty())
        return;
    m_lesson = lesson;
    m_page = page;
    m_expectedFailure = expectedFailure;
    m_readerLines = readerLines;
    m_timedOut = false;
    m_output.clear();
    m_diagnostics = {};
    m_compilerLength = 0;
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
    emit changed();
}

void Runner::finished(int exitCode, QProcess::ExitStatus exitStatus) {
    m_output += QString::fromUtf8(m_process.readAll());
    if (m_status == "compile")
        m_compilerLength = m_output.size();
    if (m_timedOut) {
        finish("timeout");
    } else if (exitStatus != QProcess::NormalExit) {
        finish("error");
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
        emit changed();
    } else {
        finish("done");
    }
}

void Runner::finish(const QString &status) {
    m_timeout.stop();
    m_status = status;
    m_diagnostics = analyzeOutput(m_output, m_compilerLength, m_status, m_readerLines);
    m_dir.reset();
    emit changed();
    m_locker.reset();
}
