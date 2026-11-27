#pragma once

#include "outputdiagnostics.h"
#include <QColor>
#include <QEventLoopLocker>
#include <QProcess>
#include <QQuickTextDocument>
#include <QTemporaryDir>
#include <QTimer>
#include <QVariantList>
#include <memory>

class Runner : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString output READ output NOTIFY changed)
    Q_PROPERTY(QVariantList guide READ guide NOTIFY changed)
    Q_PROPERTY(int lesson READ lesson NOTIFY changed)
    Q_PROPERTY(int page READ page NOTIFY changed)

public:
    explicit Runner(QObject *parent = nullptr);
    bool available() const { return !m_compiler.isEmpty(); }
    bool busy() const { return m_status == "compile" || m_status == "run"; }
    QString status() const { return m_status; }
    QString output() const { return m_output; }
    QVariantList guide() const;
    qsizetype compilerLength() const { return m_compilerLength; }
    int lesson() const { return m_lesson; }
    int page() const { return m_page; }
    void start(int lesson, int page, const QString &code, bool expectedFailure = false, qsizetype readerLines = -1);
    Q_INVOKABLE void styleOutput(QQuickTextDocument *quickDocument, const QColor &warning, const QColor &error) const;
    Q_INVOKABLE void copyOutput(int selectionStart, int selectionEnd) const;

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
    OutputDiagnostics m_diagnostics;
    qsizetype m_compilerLength = 0;
    qsizetype m_readerLines = -1;
    int m_lesson = -1;
    int m_page = -1;
    bool m_expectedFailure = false;
    bool m_timedOut = false;
};
