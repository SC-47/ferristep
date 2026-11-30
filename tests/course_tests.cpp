#include "course.h"
#include "outputdiagnostics.h"
#include "runner.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QScopeGuard>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

namespace {

bool write(const QString &path, const QByteArray &contents) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
}

QString cargoTool() {
    const auto rustup = QStandardPaths::findExecutable("cargo", {QDir::homePath() + "/.cargo/bin"});
    return rustup.isEmpty() ? QStandardPaths::findExecutable("cargo") : rustup;
}

} // namespace

class CourseTests : public QObject {
    Q_OBJECT

private slots:
    void runnerAddsRustToolDirectoryToChildPath() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString tools = dir.filePath(".cargo/bin");
        QVERIFY(QDir().mkpath(tools));
        const QString cargo = tools + "/cargo";
        const QString rustc = tools + "/rustc";
        QVERIFY(write(cargo, "#!/bin/sh\nexec rustc -vV\n"));
        QVERIFY(write(rustc, R"(#!/bin/sh
test "$PATH" = "$HOME/.cargo/bin:/usr/local/bin:/usr/bin" || exit 1
if [ "$1" = "-vV" ]; then
    echo 'found rustc'
else
    printf '#!/bin/sh\necho ran example\n' > example
    /usr/bin/chmod +x example
fi
)"));
        for (const auto &tool : {cargo, rustc})
            QVERIFY(QFile::setPermissions(tool, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        const auto home = qgetenv("HOME");
        const auto path = qgetenv("PATH");
        const auto restore = qScopeGuard([&] {
            home.isNull() ? qunsetenv("HOME") : qputenv("HOME", home);
            path.isNull() ? qunsetenv("PATH") : qputenv("PATH", path);
        });
        qputenv("HOME", dir.path().toUtf8());
        qputenv("PATH", "/usr/local/bin:/usr/bin");

        Runner runner;
        QVERIFY(runner.available());
        QVERIFY(runner.cargoAvailable());
        runner.start(0, 0, "fn main() {}");
        QTRY_VERIFY_WITH_TIMEOUT(!runner.busy(), 5000);
        QVERIFY2(runner.status() == "done", qPrintable(runner.output()));
        QCOMPARE(runner.output(), QString("ran example\n"));

        const ProjectFiles files{{"Cargo.toml", "[package]\nname = \"path_test\"\nversion = \"0.1.0\"\n"}};
        runner.startCargo(0, 1, "path", dir.path(), files, Runner::CargoMode::Test, false, true);
        QTRY_VERIFY_WITH_TIMEOUT(!runner.busy(), 5000);
        QVERIFY2(runner.status() == "done", qPrintable(runner.output()));
        QCOMPARE(runner.output(), QString("found rustc\n"));
        QCOMPARE(qgetenv("PATH"), QByteArray("/usr/local/bin:/usr/bin"));
    }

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
        QTest::newRow("borrow outlives value")
            << QString("fn main() {\n    let name;\n    {\n        let look = String::new();\n        name = &look;\n    }\n    println!(\"{name}\");\n}")
            << QString() << QStringList{"borrowedTooLong", "location|5|16"}
            << QStringList{"error", "error"};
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

    void parseCargo_data() {
        QTest::addColumn<QString>("source");
        QTest::addColumn<bool>("valid");
        QFile fixture(QStringLiteral(CARGO_FIXTURE_DIR "/cargo-demo.md"));
        QVERIFY(fixture.open(QIODevice::ReadOnly));
        const QString exercise = QString::fromUtf8(fixture.readAll()).section("\n---\n", 0, 0);
        auto replace = [&exercise](const QString &from, const QString &to) {
            QString source = exercise;
            return source.replace(from, to);
        };
        QTest::newRow("exercise") << exercise << true;
        QTest::newRow("separator inside source") << replace("mod stride;", "/*\n---\n*/\nmod stride;") << true;
        QTest::newRow("unmarked content") << replace("// file: Cargo.toml", "[package]") << false;
        QTest::newRow("missing root manifest") << replace("// file: Cargo.toml", "// file: sub/Cargo.toml") << false;
        QTest::newRow("absolute path") << replace("tests/steps.rs", "/steps.rs") << false;
        QTest::newRow("parent path") << replace("tests/steps.rs", "src/../steps.rs") << false;
        QTest::newRow("duplicate file") << replace("version = ", "// file: Cargo.toml\nversion = ") << false;
        QTest::newRow("colliding check") << replace("tests/steps.rs", "src/lib.rs") << false;
        QTest::newRow("file and directory conflict") << replace("tests/steps.rs", "src/lib.rs/check.rs") << false;
        QTest::newRow("solution adds file") << replace(
            "cargo solution\n// file: src/lib.rs", "cargo solution\n// file: src/extra.rs") << false;
        QTest::newRow("missing solution") << exercise.section("```cargo solution", 0, 0) << false;
        QTest::newRow("unclosed solution") << exercise.left(exercise.lastIndexOf("```")) << false;
        QTest::newRow("mixed example types") << (exercise + "\n```rust\nfn main() {}\n```") << false;
    }

    void parseCargo() {
        QFETCH(QString, source);
        QFETCH(bool, valid);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QFile::copy(QStringLiteral(CARGO_FIXTURE_DIR "/index.json"), dir.filePath("index.json")));
        QVERIFY(QFile::copy(QStringLiteral(CARGO_FIXTURE_DIR "/cargo-demo.json"), dir.filePath("cargo-demo.json")));
        QVERIFY(write(dir.filePath("cargo-demo.md"), source.toUtf8()));
        const Course course(dir.path());
        QCOMPARE(course.error(), valid ? QString() : dir.filePath("cargo-demo.md"));
        if (!valid)
            return;
        const auto &page = course.lessons().first().pages.first();
        QVERIFY(page.isExercise());
        QCOMPARE(page.cargo.files.size(), 3);
        QCOMPARE(page.cargo.files.first().path, QString("Cargo.toml"));
        QCOMPARE(page.cargo.files.first().text, QString("[package]\nname = \"step_demo\"\nversion = \"0.1.0\"\nedition = \"2021\"\n"));
        QCOMPARE(page.cargo.checks.first().path, QString("tests/steps.rs"));
        QCOMPARE(page.cargo.solution.size(), 2);
    }

    void projectWriting() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QString error;
        ProjectFiles files{{"Cargo.toml", "# 設定\n"}, {"src/nested/code.rs", "  // 測試\n"}, {"src/empty.rs", ""}};
        QVERIFY2(writeProject(dir.path(), files, error), qPrintable(error));
        QVERIFY2(writeProject(dir.path(), files, error), qPrintable(error));
        for (const auto &entry : files) {
            QFile file(dir.filePath(entry.path));
            QVERIFY(file.open(QIODevice::ReadOnly));
            QCOMPARE(file.readAll(), entry.text.toUtf8());
        }
        files.append(ProjectFile{"../escape", "bad"});
        QVERIFY(!writeProject(dir.path(), files, error));
        files.removeLast();
        QVERIFY(QFile::link(dir.filePath("src/empty.rs"), dir.filePath("src/alias.rs")));
        files.append(ProjectFile{"src/alias.rs", "bad"});
        QVERIFY(!writeProject(dir.path(), files, error));
    }

    void offlineCargoError() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto home = qgetenv("CARGO_HOME");
        const auto restore = qScopeGuard([&] { home.isNull() ? qunsetenv("CARGO_HOME") : qputenv("CARGO_HOME", home); });
        qputenv("CARGO_HOME", dir.filePath("cargo-home").toUtf8());
        const ProjectFiles files{{"Cargo.toml", "[package]\nname = \"offline_demo\"\nversion = \"0.1.0\"\nedition = \"2021\"\n"
                                                "[dependencies]\nferristep_cache_miss = \"1\"\n"},
                                 {"src/main.rs", "fn main() {}\n"}};
        Runner runner;
        QVERIFY(runner.cargoAvailable());
        runner.startCargo(0, 0, "offline", dir.path(), files, Runner::CargoMode::Run, true, true);
        QTRY_VERIFY_WITH_TIMEOUT(!runner.busy(), 30000);
        QCOMPARE(runner.status(), QString("cargoDownload"));
    }

    void stopWindowExample() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const ProjectFiles files{
            {"Cargo.toml", "[package]\nname = \"stop_demo\"\nversion = \"0.1.0\"\nedition = \"2021\"\n"},
            {"src/main.rs", R"(fn main() {
                println!("Window example is still running");
                std::thread::sleep(std::time::Duration::from_secs(90));
            })"}
        };
        Runner runner;
        QVERIFY(runner.cargoAvailable());
        runner.startCargo(0, 0, "stop", dir.path(), files, Runner::CargoMode::Window, false, true);
        QTRY_VERIFY_WITH_TIMEOUT(runner.output().contains("Window example is still running"), 30000);
        QVERIFY(runner.busy());
        runner.stop();
        QTRY_VERIFY_WITH_TIMEOUT(!runner.busy(), 5000);
        QCOMPARE(runner.status(), QString("stopped"));
        QVERIFY(runner.output().contains("Window example is still running"));
    }

    void validateCargo_data() {
        QTest::addColumn<QString>("root");
        QTest::addColumn<int>("lesson");
        QTest::addColumn<int>("page");
        QTest::addColumn<QString>("expected");
        for (const QString &root : {QString(":/lessons"), QStringLiteral(CARGO_FIXTURE_DIR)}) {
            const Course course(root);
            QVERIFY2(course.error().isEmpty(), qPrintable(course.error()));
            for (int li = 0; li < course.lessons().size(); ++li) {
                const auto &lesson = course.lessons()[li];
                for (int pi = 0; pi < lesson.pages.size(); ++pi) {
                    const auto &page = lesson.pages[pi];
                    if (page.cargo.files.isEmpty())
                        continue;
                    const QString row = lesson.id + "/" + QString::number(pi + 1);
                    if (page.cargo.isExercise()) {
                        QTest::newRow(qPrintable(row + "/solution")) << root << li << pi << QString("solution");
                        QTest::newRow(qPrintable(row + "/starter")) << root << li << pi << QString("starter");
                    } else if (page.cargo.opensWindow) {
                        QTest::newRow(qPrintable(row)) << root << li << pi << QString("build");
                    } else {
                        QTest::newRow(qPrintable(row)) << root << li << pi << QString(page.shouldFail ? "reject" : "run");
                    }
                }
            }
        }
    }

    void validateCargo() {
        QFETCH(QString, root);
        QFETCH(int, lesson);
        QFETCH(int, page);
        QFETCH(QString, expected);
        const Course course(root);
        const auto &project = course.lessons()[lesson].pages[page].cargo;
        auto files = project.files + project.checks;
        if (expected == "solution")
            for (auto &file : files)
                if (const auto *solution = findProjectFile(project.solution, file.path))
                    file.text = solution->text;

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const bool online = qgetenv("FERRISTEP_ONLINE_TESTS") == "1";
        const auto home = qgetenv("CARGO_HOME");
        const auto restore = qScopeGuard([&] { home.isNull() ? qunsetenv("CARGO_HOME") : qputenv("CARGO_HOME", home); });
        if (!online)
            qputenv("CARGO_HOME", dir.filePath("cargo-home").toUtf8());

        // Cargo classifies dependency sources without reading a registry. Also
        // inspect nested manifests for dependencies of local path packages.
        const auto metadataDir = dir.filePath("metadata");
        QString error;
        QVERIFY2(writeProject(metadataDir, files, error), qPrintable(error));
        for (const auto &file : files) {
            if (online || QFileInfo(file.path).fileName() != "Cargo.toml")
                continue;
            QProcess metadata;
            metadata.setWorkingDirectory(metadataDir);
            metadata.start(cargoTool(), {"metadata", "--offline", "--no-deps", "--format-version=1",
                                         "--manifest-path", file.path});
            QVERIFY(metadata.waitForFinished());
            QCOMPARE(metadata.exitStatus(), QProcess::NormalExit);
            const auto errors = metadata.readAllStandardError();
            QVERIFY2(metadata.exitCode() == 0, errors.constData());
            const auto document = QJsonDocument::fromJson(metadata.readAllStandardOutput());
            const auto packages = document.object().value("packages").toArray();
            QVERIFY(!packages.isEmpty());
            for (const auto &package : packages)
                for (const auto &dep : package.toObject().value("dependencies").toArray())
                    if (dep.toObject().value("source").isString())
                        QSKIP("External Cargo dependencies require FERRISTEP_ONLINE_TESTS=1.");
        }

        Runner runner;
        QVERIFY(runner.cargoAvailable());
        const auto mode = project.isExercise() ? Runner::CargoMode::Test
                                              : project.opensWindow ? Runner::CargoMode::Build : Runner::CargoMode::Run;
        runner.startCargo(lesson, page, "validation", dir.path(), files, mode, expected == "reject", !online);
        QTRY_VERIFY_WITH_TIMEOUT(!runner.busy(), online ? 125000 : 30000);
        const QString output = runner.output();
        const auto guide = runner.guide();
        if (expected == "starter") {
            QVERIFY2(runner.status() == "error", qPrintable(output));
            QVERIFY2(cargoRejected(QStringView(output).first(cargoCompilerLength(output)))
                     || std::any_of(guide.cbegin(), guide.cend(), [](const QVariant &entry) {
                            return entry.toMap().value("kind") == "cargoTestFailed";
                        }), qPrintable(output));
        } else {
            QVERIFY2(runner.status() == (expected == "reject" ? "rejected" : "done"), qPrintable(output));
        }
        if (root == QStringLiteral(CARGO_FIXTURE_DIR)) {
            QStringList kinds;
            for (const auto &entry : guide)
                kinds << entry.toMap().value("kind").toString();
            if (expected == "starter")
                QVERIFY(kinds.contains("cargoTestFailed"));
            if (project.isExercise())
                QVERIFY(kinds.contains("cargoTestCounts"));
            if (expected == "reject")
                QVERIFY(kinds.contains("fileLocation"));
            if (expected == "run")
                QVERIFY(output.endsWith("4\n"));
            if (expected == "build") {
                QVERIFY(output.contains("Finished"));
                QVERIFY(!output.contains("Running "));
            }
        }
    }

    void loadEntireCourse() {
        Course course;
        QVERIFY2(course.error().isEmpty(), qPrintable(course.error()));
        QCOMPARE(course.lessons().size(), 83);
        for (qsizetype i = 0; i < course.lessons().size(); ++i) {
            const auto &lesson = course.lessons()[i];
            QVERIFY2(lesson.id.startsWith(QString::number(i).rightJustified(2, '0') + '-'), qPrintable(lesson.id));
            QVERIFY2(lesson.pages.size() >= 2, qPrintable(lesson.id));
            const bool shouldFail = lesson.id == "07-errors";
            QVERIFY2(std::any_of(lesson.pages.begin(), lesson.pages.end(),
                                 [shouldFail](const Page &p) {
                                     return (!p.code.isEmpty() || !p.cargo.files.isEmpty()) && p.shouldFail == shouldFail;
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
