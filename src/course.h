#pragma once

#include "cargoproject.h"

#include <QStringList>
#include <QVariantList>
#include <QVector>

struct Page {
    QString title;
    QVariantList before;
    QString code;
    QVariantList after;
    bool shouldFail = false;
    QString starter;
    QString check;
    QString solution;
    CargoProject cargo;

    bool isExercise() const { return !starter.isEmpty() || cargo.isExercise(); }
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
