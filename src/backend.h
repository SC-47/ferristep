#pragma once

#include "runner.h"
#include "course.h"
#include <QJsonObject>
#include <QMap>
#include <QObject>
#include <QVariantMap>

class Translator;

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(Runner *runner READ runner CONSTANT)
    Q_PROPERTY(QStringList titles READ titles NOTIFY courseChanged)
    Q_PROPERTY(QString courseError READ courseError NOTIFY courseChanged)
    Q_PROPERTY(QString progressError READ progressError NOTIFY changed)
    Q_PROPERTY(QStringList completed READ completed NOTIFY changed)
    Q_PROPERTY(int lesson READ lesson NOTIFY changed)
    Q_PROPERTY(int page READ page NOTIFY changed)
    Q_PROPERTY(int readingPages READ readingPages NOTIFY changed)
    Q_PROPERTY(int questionCount READ questionCount NOTIFY changed)
    Q_PROPERTY(QVariantMap reading READ reading NOTIFY changed)
    Q_PROPERTY(QStringList projectFiles READ projectFiles NOTIFY pageChanged)
    Q_PROPERTY(int projectFile READ projectFile NOTIFY changed)
    Q_PROPERTY(bool projectFileEditable READ projectFileEditable NOTIFY changed)
    Q_PROPERTY(QString projectFileText READ projectFileText NOTIFY changed)
    Q_PROPERTY(QString exerciseCode READ exerciseCode NOTIFY changed)
    Q_PROPERTY(QString exerciseSolution READ exerciseSolution NOTIFY changed)
    Q_PROPERTY(bool exercisePassed READ exercisePassed NOTIFY changed)
    Q_PROPERTY(QVariantMap question READ question NOTIFY changed)
    Q_PROPERTY(int selected READ selected NOTIFY changed)
    Q_PROPERTY(bool checked READ checked NOTIFY changed)
    Q_PROPERTY(bool correct READ correct NOTIFY changed)

public:
    explicit Backend(const QString &directory = {}, QObject *parent = nullptr,
                     const QString &courseRoot = QStringLiteral(":/lessons"), const Translator *translator = nullptr);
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
    QStringList projectFiles() const;
    int projectFile() const { return m_projectFile; }
    bool projectFileEditable() const;
    QString projectFileText() const;
    QString exerciseCode() const;
    QString exerciseSolution() const;
    bool exercisePassed() const;
    QVariantMap question() const;
    int selected() const { return m_selected; }
    bool checked() const { return m_checked; }
    bool correct() const;

    Q_INVOKABLE void openLesson(int index);
    Q_INVOKABLE void openPage(int index);
    Q_INVOKABLE void choose(int index);
    Q_INVOKABLE void advance();
    Q_INVOKABLE void selectProjectFile(int index);
    Q_INVOKABLE void setExerciseCode(const QString &code);
    Q_INVOKABLE void resetExercise();

signals:
    void courseChanged();
    void changed();
    void pageChanged();

private:
    void reloadCourse(const QString &language);
    const Page *currentPage() const;
    const ProjectFile *activeProjectFile() const;
    const Page *currentExercise() const;
    QJsonValue exerciseValue(const QString &key) const;
    void saveExerciseChange(int lesson, int page, const QString &key, const QJsonValue &value);
    const Question *currentQuestion() const;
    void restoreSelection();
    void restoreProjectFile();
    bool readProgress(QJsonObject &state);
    bool persist(bool submit);
    bool passed(const Lesson &lesson, const QJsonObject &answers) const;

    QString m_courseRoot;
    QString m_courseLanguage;
    Course m_course;
    Runner m_runner;
    QString m_directory;
    QString m_progressError;
    QJsonObject m_progress;
    QMap<QPair<int, int>, QJsonObject> m_exerciseChanges;
    int m_lesson = 0;
    int m_page = 0;
    int m_projectFile = -1;
    int m_selected = -1;
    bool m_checked = false;
};
