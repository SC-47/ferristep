#pragma once

#include <QEventLoopLocker>
#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>
#include <memory>

class Runner : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString output READ output NOTIFY changed)
    Q_PROPERTY(int lesson READ lesson NOTIFY changed)
    Q_PROPERTY(int page READ page NOTIFY changed)

public:
    explicit Runner(QObject *parent = nullptr);
    bool available() const { return !m_compiler.isEmpty(); }
    bool busy() const { return m_status == "compile" || m_status == "run"; }
    QString status() const { return m_status; }
    QString output() const { return m_output; }
    int lesson() const { return m_lesson; }
    int page() const { return m_page; }
    void start(int lesson, int page, const QString &code, bool expectedFailure = false);

signals:
    void changed();

private:
    void finish(const QString &status);
    void finished(int exitCode, QProcess::ExitStatus exitStatus);

    QString m_compiler;
    std::unique_ptr<QTemporaryDir> m_dir;
    std::unique_ptr<QEventLoopLocker> m_locker;
    QProcess m_process;
    QTimer m_timeout;
    QString m_status;
    QString m_output;
    int m_lesson = -1;
    int m_page = -1;
    bool m_expectedFailure = false;
    bool m_timedOut = false;
};
