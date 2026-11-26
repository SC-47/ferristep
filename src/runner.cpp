#include "runner.h"

#include <QDir>
#include <QFile>
#include <QStandardPaths>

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

void Runner::start(int lesson, int page, const QString &code, bool expectedFailure) {
    if (busy() || !available() || code.isEmpty())
        return;
    m_lesson = lesson;
    m_page = page;
    m_expectedFailure = expectedFailure;
    m_timedOut = false;
    m_output.clear();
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
    m_dir.reset();
    emit changed();
    m_locker.reset();
}
