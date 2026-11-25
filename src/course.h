#pragma once

#include <QStringList>
#include <QVector>

struct Page {
    QString title;
    QString before;
    QString code;
    QString after;
    bool shouldFail = false;
};

struct Question {
    QString prompt;
    QStringList options;
    int correct;
    QString explanation;
};

struct Lesson {
    QString id;
    QString previousId;
    QString title;
    QVector<Page> pages;
    QVector<Question> quiz;
};

class Course {
public:
    explicit Course(const QString &root = QStringLiteral(":/lessons"));
    const QVector<Lesson> &lessons() const { return m_lessons; }
    QString error() const { return m_error; }

private:
    QVector<Lesson> m_lessons;
    QString m_error;
};
