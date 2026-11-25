#pragma once

#include "runner.h"
#include <QJsonObject>
#include <QObject>
#include <QVariantMap>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(Runner *runner READ runner CONSTANT)
    Q_PROPERTY(QStringList titles READ titles CONSTANT)
    Q_PROPERTY(QString courseError READ courseError CONSTANT)
    Q_PROPERTY(QString progressError READ progressError NOTIFY changed)
    Q_PROPERTY(QStringList completed READ completed NOTIFY changed)
    Q_PROPERTY(int lesson READ lesson NOTIFY changed)
    Q_PROPERTY(int page READ page NOTIFY changed)
    Q_PROPERTY(int readingPages READ readingPages NOTIFY changed)
    Q_PROPERTY(int questionCount READ questionCount NOTIFY changed)
    Q_PROPERTY(QVariantMap reading READ reading NOTIFY changed)
    Q_PROPERTY(QVariantMap question READ question NOTIFY changed)
    Q_PROPERTY(int selected READ selected NOTIFY changed)
    Q_PROPERTY(bool checked READ checked NOTIFY changed)
    Q_PROPERTY(bool correct READ correct NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    explicit Backend(const QString &directory = {}, QObject *parent = nullptr);
    int count() const { return m_count; }
    Q_INVOKABLE void primaryAction() { ++m_count; emit countChanged(); }
    Runner *runner() { return &m_runner; }
    Q_INVOKABLE void runExample();
    QStringList titles() const;
    QString courseError() const { return m_course.error(); }
    QString progressError() const { return m_progressError; }
    QStringList completed() const;
    int lesson() const { return m_lesson; }
    int page() const { return m_page; }
    int readingPages() const;
    int questionCount() const;
    QVariantMap reading() const;
    QVariantMap question() const;
    int selected() const { return m_selected; }
    bool checked() const { return m_checked; }
    bool correct() const;

    Q_INVOKABLE void openLesson(int index);
    Q_INVOKABLE void openPage(int index);
    Q_INVOKABLE void choose(int index);
    Q_INVOKABLE void advance();

signals:
    void changed();
    void countChanged();

private:
    const Question *currentQuestion() const;
    void restoreSelection();
    bool readProgress(QJsonObject &state);
    bool persist(bool submit);
    bool passed(const Lesson &lesson, const QJsonObject &answers) const;

    Course m_course;
    Runner m_runner;
    QString m_directory;
    QString m_progressError;
    QJsonObject m_progress;
    int m_lesson = 0;
    int m_page = 0;
    int m_selected = -1;
    bool m_checked = false;
    int m_count = 0;
};
