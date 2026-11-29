#include "course.h"
#include "outputdiagnostics.h"
#include "runner.h"

#include <QDir>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

class CourseTests : public QObject {
    Q_OBJECT

private slots:
    void explainOutput_data() {
        QTest::addColumn<QString>("reader");
        QTest::addColumn<QString>("check");
        QTest::addColumn<QStringList>("guide");
        QTest::addColumn<QStringList>("kinds");
        QTest::newRow("unused variable")
            << QString("fn main() { let name = \"Rust\"; }") << QString()
            << QStringList{"unusedVariable|name", "location|1|17", "finished"}
            << QStringList{"warning", "warningSummary"};
        QTest::newRow("use after move")
            << QString("fn main() { let a = String::new(); let b = a; println!(\"{a} {b}\"); }") << QString()
            << QStringList{"moved", "location|1|58"} << QStringList{"error", "error"};
        QTest::newRow("mismatched types")
            << QString("fn main() { let _: u32 = \"Rust\"; }") << QString()
            << QStringList{"types", "location|1|26"} << QStringList{"error", "error"};
        QTest::newRow("todo panic")
            << QString("fn main() { todo!() }") << QString()
            << QStringList{"todo"} << QStringList{"panic"};
        QTest::newRow("assertion")
            << QString("fn value() -> i32 { 6 }")
            << QString("fn main() { assert_eq!(value(), 4); }")
            << QStringList{"assertion|6|4"} << QStringList{"panic"};
        QTest::newRow("hidden location")
            << QString("fn value() -> i32 { 1 }")
            << QString("fn main() { let _: bool = value(); }")
            << QStringList{"types", "hiddenLocation"} << QStringList{"error", "error"};
        QTest::newRow("ordinary panic")
            << QString("fn main() { panic!(\"something broke\"); }") << QString()
            << QStringList{"panic|something broke", "location|1|13"} << QStringList{"panic"};
        QTest::newRow("panic in hidden check")
            << QString("fn value() -> i32 { 6 }")
            << QString("fn main() { println!(\"before\"); assert!(value() == 4); }")
            << QStringList{"panic|assertion failed: value() == 4", "hiddenLocation"}
            << QStringList{"normal", "panic"};
        QTest::newRow("passed with diagnostic-like stdout")
            << QString("fn value() -> i32 { 4 }")
            << QString("fn main() { println!(\"warning: printed by the program\"); assert_eq!(value(), 4); }")
            << QStringList{"passed"} << QStringList{"normal"};
    }

    void explainOutput() {
        QFETCH(QString, reader);
        QFETCH(QString, check);
        QFETCH(QStringList, guide);
        QFETCH(QStringList, kinds);
        const bool exercise = !check.isEmpty();
        Runner runner;
        QVERIFY(runner.available());
        runner.start(0, 0, exercise ? reader + '\n' + check : reader);
        QTRY_VERIFY_WITH_TIMEOUT(!runner.busy(), 30000);
        const auto result = analyzeOutput(runner.output(), runner.compilerLength(), runner.status(),
                                          exercise ? reader.count('\n') + 1 : -1);
        QStringList actualGuide, actualKinds;
        for (const auto &item : result.guide)
            actualGuide << (QStringList{item.kind} + item.values).join('|');
        for (const auto &block : result.blocks)
            actualKinds << block.kind;
        QCOMPARE(actualGuide, guide);
        QCOMPARE(actualKinds, kinds);
    }

    void parseExercise_data() {
        QTest::addColumn<QString>("fences");
        QTest::addColumn<bool>("valid");
        const QString starter = "```exercise\nfn length() { todo!() }\n```\n";
        const QString check = "```check\nfn main() { assert!(true); }\n```\n";
        const QString solution = "```solution\nfn length() {}\n```\n";
        QTest::newRow("complete") << (starter + check + solution) << true;
        QTest::newRow("no checks") << (starter + solution) << false;
        QTest::newRow("no solution") << (starter + check) << false;
        QTest::newRow("stray checks") << check << false;
        QTest::newRow("unclosed solution") << (starter + check + solution.chopped(4)) << false;
        QTest::newRow("duplicate exercise") << (starter + check + solution + starter) << false;
        QTest::newRow("with example") << (starter + check + solution + "```rust\nfn main() {}\n```\n") << false;
    }

    void parseExercise() {
        QFETCH(QString, fences);
        QFETCH(bool, valid);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QFile index(dir.filePath("index.json"));
        QVERIFY(index.open(QIODevice::WriteOnly));
        index.write(R"([{"id":"exercise","title":"Lesson"}])");
        index.close();
        QFile quiz(dir.filePath("exercise.json"));
        QVERIFY(quiz.open(QIODevice::WriteOnly));
        quiz.write(R"([
            {"prompt":"One","options":["A","B"],"correct":0,"explanation":"A"},
            {"prompt":"Two","options":["A","B"],"correct":0,"explanation":"A"},
            {"prompt":"Three","options":["A","B"],"correct":0,"explanation":"A"}
        ])");
        quiz.close();
        QFile markdown(dir.filePath("exercise.md"));
        QVERIFY(markdown.open(QIODevice::WriteOnly));
        markdown.write(("## Exercise\n\nWrite a function.\n\n" + fences).toUtf8());
        markdown.close();
        const Course course(dir.path());
        QCOMPARE(course.error(), valid ? QString() : markdown.fileName());
        if (!valid)
            return;
        const Page &page = course.lessons().first().pages.first();
        QCOMPARE(page.starter, QString("fn length() { todo!() }"));
        QCOMPARE(page.check, QString("fn main() { assert!(true); }"));
        QCOMPARE(page.solution, QString("fn length() {}"));
        QVERIFY(page.code.isEmpty());
        QCOMPARE(page.before.size(), 1);
        QCOMPARE(page.before.first().toMap().value("text").toString(), QString("Write a function."));
        QVERIFY(page.after.isEmpty());
    }

    void loadEntireCourse() {
        Course course;
        QVERIFY2(course.error().isEmpty(), qPrintable(course.error()));
        QCOMPARE(course.lessons().size(), 50);
        for (const Lesson &lesson : course.lessons()) {
            QVERIFY2(lesson.pages.size() >= 2, qPrintable(lesson.id));
            const bool shouldFail = lesson.id == "07-errors";
            QVERIFY2(std::any_of(lesson.pages.begin(), lesson.pages.end(),
                                 [shouldFail](const Page &p) {
                                     return !p.code.isEmpty() && p.shouldFail == shouldFail;
                                 }), qPrintable(lesson.id));
        }
    }

    void beginnerLessonsIncludeExercises() {
        const Course course;
        const QStringList beginnerLessons{"00-steps", "01-first-program", "02-variables", "03-types",
                                          "04-decisions", "05-loops", "06-functions", "07-errors",
                                          "08-memory-places", "09-ownership", "10-borrowing", "11-text",
                                          "12-slices", "13-handoff", "14-characters", "15-player-states",
                                          "16-optional-results", "17-backpack", "18-tables-and-sets",
                                          "19-gear-iterators", "20-player-loadout", "21-problem-solving",
                                          "22-hash-table-pairs", "23-two-pointers", "24-sliding-window",
                                          "25-stacks", "26-monotonic-stack", "27-binary-search",
                                          "28-recursion", "29-linked-lists",
                                          "30-tree-traversals", "31-trie", "32-heaps", "33-backtracking",
                                          "34-graph-search", "35-topological-sort", "36-union-find",
                                          "37-dijkstra", "38-one-dimensional-dp", "39-two-dimensional-dp",
                                          "40-greedy", "41-intervals", "42-bit-flags"};
        QVERIFY2(course.error().isEmpty(), qPrintable(course.error()));
        QVERIFY(course.lessons().size() >= beginnerLessons.size());
        for (qsizetype i = 0; i < beginnerLessons.size(); ++i) {
            const auto &lesson = course.lessons()[i];
            QCOMPARE(lesson.id, beginnerLessons[i]);
            qsizetype exerciseIndex = lesson.pages.size() - 1;
            QString exerciseTitle = "自己試試";
            if (lesson.id == "20-player-loadout") {
                QCOMPARE(lesson.pages.last().title, QString("帶得走的觀念"));
                --exerciseIndex;
                exerciseTitle = "專案｜角色與配置表";
            } else if (lesson.id == "42-bit-flags") {
                QCOMPARE(lesson.pages.last().title, QString("帶得走的觀念"));
                const auto &project = lesson.pages[exerciseIndex - 1];
                QCOMPARE(project.title, QString("專案｜技能樹與關卡規劃器"));
                QVERIFY(project.starter.contains("todo!()"));
                QVERIFY(project.check.contains("assert_eq!"));
                exerciseIndex -= 2;
            }
            const auto &exercise = lesson.pages[exerciseIndex];
            QCOMPARE(exercise.title, exerciseTitle);
            QVERIFY(exercise.starter.contains("todo!()"));
            QVERIFY(exercise.check.contains("assert_eq!"));
        }
    }

    void compileExamples_data() {
        QTest::addColumn<QString>("code");
        QTest::addColumn<QString>("expected");
        Course course;
        QVERIFY2(course.error().isEmpty(), qPrintable(course.error()));
        for (const auto &lesson : course.lessons())
            for (qsizetype i = 0; i < lesson.pages.size(); ++i) {
                const auto &page = lesson.pages[i];
                const QString name = lesson.id + "/" + QString::number(i + 1);
                if (!page.code.isEmpty())
                    QTest::newRow(qPrintable(name)) << page.code << QString(page.shouldFail ? "reject" : "pass");
                if (!page.starter.isEmpty()) {
                    QTest::newRow(qPrintable(name + "/solution")) << (page.solution + "\n" + page.check) << QString("pass");
                    QTest::newRow(qPrintable(name + "/starter")) << (page.starter + "\n" + page.check) << QString("fail");
                }
            }
    }

    void compileExamples() {
        QFETCH(QString, code);
        QFETCH(QString, expected);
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
        QVERIFY(process.waitForStarted());
        QVERIFY(process.waitForFinished(30000));
        QCOMPARE(process.exitStatus(), QProcess::NormalExit);
        const QByteArray errors = process.readAllStandardError();
        if (expected == "reject") {
            QVERIFY2(process.exitCode() != 0, errors.constData());
            QVERIFY2(errors.contains("error[E"), errors.constData());
            return;
        }
        if (expected == "fail" && process.exitCode() != 0)
            return;
        QVERIFY2(process.exitCode() == 0, errors.constData());
        process.start(dir.filePath("example"), {});
        QVERIFY(process.waitForStarted());
        QVERIFY(process.waitForFinished(5000));
        QCOMPARE(process.exitStatus(), QProcess::NormalExit);
        const QByteArray output = process.readAllStandardError();
        QCOMPARE(process.exitCode(), expected == "fail" ? 101 : 0);
        if (expected == "fail")
            QVERIFY2(output.contains("panicked at"), output.constData());
    }
};

QTEST_GUILESS_MAIN(CourseTests)
#include "course_tests.moc"
