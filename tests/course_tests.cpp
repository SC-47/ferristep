#include "course.h"

#include <QDir>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

class CourseTests : public QObject {
    Q_OBJECT

private slots:
    void loadEntireCourse() {
        Course course;
        QVERIFY2(course.error().isEmpty(), qPrintable(course.error()));
        QCOMPARE(course.lessons().size(), 18);
        for (const Lesson &lesson : course.lessons()) {
            QVERIFY2(lesson.pages.size() >= 2, qPrintable(lesson.id));
            QVERIFY(std::any_of(lesson.pages.begin(), lesson.pages.end(),
                                [](const Page &p) { return !p.code.isEmpty() && !p.shouldFail; }));
        }
    }

    void compileExamples_data() {
        QTest::addColumn<QString>("code");
        QTest::addColumn<bool>("shouldFail");
        Course course;
        QVERIFY2(course.error().isEmpty(), qPrintable(course.error()));
        for (const auto &lesson : course.lessons())
            for (qsizetype i = 0; i < lesson.pages.size(); ++i) {
                const auto &page = lesson.pages[i];
                if (!page.code.isEmpty())
                    QTest::newRow(qPrintable(lesson.id + "/" + QString::number(i + 1))) << page.code << page.shouldFail;
            }
    }

    void compileExamples() {
        QFETCH(QString, code);
        QFETCH(bool, shouldFail);
        QString rustc = QStandardPaths::findExecutable("rustc");
        if (rustc.isEmpty())
            rustc = QStandardPaths::findExecutable("rustc", {QDir::homePath() + "/.cargo/bin"});
        QVERIFY2(!rustc.isEmpty(), "The example suite requires rustc.");
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QFile source(dir.filePath("main.rs"));
        QVERIFY(source.open(QIODevice::WriteOnly));
        QCOMPARE(source.write(code.toUtf8()), code.toUtf8().size());
        source.close();
        QProcess process;
        process.setWorkingDirectory(dir.path());
        process.start(rustc, {"--edition=2021", "main.rs", "-o", "example"});
        QVERIFY(process.waitForFinished(30000));
        QCOMPARE(process.exitStatus(), QProcess::NormalExit);
        const QByteArray errors = process.readAllStandardError();
        QVERIFY2((process.exitCode() != 0) == shouldFail, errors.constData());
        if (shouldFail) {
            QVERIFY2(errors.contains("E0382") || errors.contains("E0502"), errors.constData());
        } else {
            process.start(dir.filePath("example"), {});
            QVERIFY(process.waitForFinished(5000));
            QCOMPARE(process.exitStatus(), QProcess::NormalExit);
            QCOMPARE(process.exitCode(), 0);
            QVERIFY(!process.readAllStandardOutput().trimmed().isEmpty());
        }
    }
};

QTEST_GUILESS_MAIN(CourseTests)
#include "course_tests.moc"
