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

    void cargoRunsTheCurrentProjectAfterSwitchingBack() {
        // Two versions of a project share Cargo's target directory. Going back
        // to the first must not run or test what was built for the second.
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto project = [](int steps) {
            const QString value = QString::number(steps);
            return ProjectFiles{
                {"Cargo.toml", "[package]\nname = \"switch_demo\"\nversion = \"0.1.0\"\nedition = \"2021\"\n"},
                {"src/lib.rs", "pub fn steps() -> u32 { " + value + " }\n"},
                {"src/main.rs", "fn main() { println!(\"steps: {}\", switch_demo::steps()); }\n"},
                {"tests/steps.rs", "#[test]\nfn takes_two() { assert_eq!(switch_demo::steps(), 2); }\n"}};
        };
        Runner runner;
        QVERIFY(runner.cargoAvailable());
        for (const int steps : {1, 2, 1, 2, 2}) {
            runner.startCargo(0, 0, "switch", dir.path(), project(steps), Runner::CargoMode::Run, false, true);
            QTRY_VERIFY_WITH_TIMEOUT(!runner.busy(), 30000);
            QVERIFY2(runner.output().endsWith("steps: " + QString::number(steps) + '\n'), qPrintable(runner.output()));
        }
        for (const int steps : {1, 2, 1, 2, 2}) {
            runner.startCargo(0, 0, "switch", dir.path(), project(steps), Runner::CargoMode::Test, false, true);
            QTRY_VERIFY_WITH_TIMEOUT(!runner.busy(), 30000);
            QVERIFY2(runner.status() == (steps == 2 ? "done" : "error"), qPrintable(runner.output()));
        }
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
        QTest::addColumn<QString>("language");
        QTest::addColumn<int>("lesson");
        QTest::addColumn<int>("page");
        QTest::addColumn<QString>("expected");
        const QString curriculum = ":/lessons";
        const QList<QPair<QString, QString>> courses{
            {curriculum, "zh-TW"}, {curriculum, "en"}, {QStringLiteral(CARGO_FIXTURE_DIR), "zh-TW"}
        };
        for (const auto &[root, language] : courses) {
            const Course course(root, language);
            QVERIFY2(course.error().isEmpty(), qPrintable(course.error()));
            for (int li = 0; li < course.lessons().size(); ++li) {
                const auto &lesson = course.lessons()[li];
                if (language == "en" && !QFile::exists(root + "/en/" + lesson.id + ".md"))
                    continue;
                for (int pi = 0; pi < lesson.pages.size(); ++pi) {
                    const auto &page = lesson.pages[pi];
                    if (page.cargo.files.isEmpty())
                        continue;
                    const QString row = language + "/" + lesson.id + "/" + QString::number(pi + 1);
                    if (page.cargo.isExercise()) {
                        QTest::newRow(qPrintable(row + "/solution")) << root << language << li << pi << QString("solution");
                        QTest::newRow(qPrintable(row + "/starter")) << root << language << li << pi << QString("starter");
                    } else if (page.cargo.opensWindow) {
                        QTest::newRow(qPrintable(row)) << root << language << li << pi << QString("build");
                    } else {
                        QTest::newRow(qPrintable(row)) << root << language << li << pi << QString(page.shouldFail ? "reject" : "run");
                    }
                }
            }
        }
    }

    void validateCargo() {
        QFETCH(QString, root);
        QFETCH(QString, language);
        QFETCH(int, lesson);
        QFETCH(int, page);
        QFETCH(QString, expected);
        const Course course(root, language);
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

    void localizedFilesCanFallBackIndependently() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkdir("en"));
        QVERIFY(write(dir.filePath("index.json"), R"([
            {"id":"reading","title":"中文課名","title_en":"English lesson"},
            {"id":"quiz","title":"中文測驗","title_en":"English quiz"}
        ])"));
        const QByteArray quiz = R"([
            {"prompt":"一","options":["甲","乙"],"correct":0,"explanation":"甲"},
            {"prompt":"二","options":["甲","乙"],"correct":1,"explanation":"乙"},
            {"prompt":"三","options":["甲","乙"],"correct":0,"explanation":"甲"}
        ])";
        for (const QString &id : {QString("reading"), QString("quiz")}) {
            QVERIFY(write(dir.filePath(id + ".md"), "## 中文頁名\n\n內容\n"));
            QVERIFY(write(dir.filePath(id + ".json"), quiz));
        }
        QVERIFY(write(dir.filePath("en/reading.md"),
                      "## English page\n\nText\n\n> ⚠️ Intuition trap\n>\n> Watch out.\n"));
        QVERIFY(write(dir.filePath("en/quiz.json"), R"([
            {"prompt":"One","options":["A","B"],"correct":0,"explanation":"A"},
            {"prompt":"Two","options":["A","B"],"correct":1,"explanation":"B"},
            {"prompt":"Three","options":["A","B"],"correct":0,"explanation":"A"}
        ])"));

        for (const QString &language : {QString("en"), QString("zh-TW"), QString("fr")}) {
            const Course course(dir.path(), language);
            QVERIFY2(course.error().isEmpty(), qPrintable(course.error()));
            QCOMPARE(course.lessons().size(), 2);
            const auto &reading = course.lessons()[0];
            const auto &quizOnly = course.lessons()[1];
            const bool chinese = language == "zh-TW";
            QCOMPARE(reading.title, chinese ? QString("中文課名") : QString("English lesson"));
            QCOMPARE(reading.pages.first().title, chinese ? QString("中文頁名") : QString("English page"));
            QCOMPARE(reading.quiz.first().prompt, QString("一"));
            QCOMPARE(quizOnly.title, chinese ? QString("中文測驗") : QString("English quiz"));
            QCOMPARE(quizOnly.pages.first().title, QString("中文頁名"));
            QCOMPARE(quizOnly.quiz.first().prompt, chinese ? QString("一") : QString("One"));
            if (!chinese) {
                const auto trap = reading.pages.first().before.last().toMap();
                QVERIFY(trap.value("trap").toBool());
                QCOMPARE(trap.value("text").toString(), QString("**⚠️ Intuition trap**\n\nWatch out."));
            }
        }
    }

    void bundledTranslationsMatchSource() {
        const Course chinese(":/lessons", "zh-TW");
        const Course english;
        QVERIFY2(chinese.error().isEmpty(), qPrintable(chinese.error()));
        QVERIFY2(english.error().isEmpty(), qPrintable(english.error()));
        QCOMPARE(english.lessons().size(), chinese.lessons().size());

        QStringList bundled = QDir(":/lessons/en").entryList({"*.md", "*.json"}, QDir::Files);
        for (qsizetype i = 0; i < chinese.lessons().size(); ++i) {
            const auto &source = chinese.lessons()[i];
            const auto &translated = english.lessons()[i];
            QCOMPARE(translated.id, source.id);
            // Every lesson has an English title, translated or not yet.
            QVERIFY(translated.title != source.title);
            if (bundled.removeOne(source.id + ".md")) {
                // Saved pages and exercises use the same position in both languages.
                QCOMPARE(translated.pages.size(), source.pages.size());
                for (qsizetype page = 0; page < source.pages.size(); ++page)
                    QCOMPARE(translated.pages[page].isExercise(), source.pages[page].isExercise());
            } else {
                QCOMPARE(translated.pages.first().title, source.pages.first().title);
            }
            if (bundled.removeOne(source.id + ".json")) {
                QCOMPARE(translated.quiz.size(), source.quiz.size());
                for (qsizetype question = 0; question < source.quiz.size(); ++question) {
                    QCOMPARE(translated.quiz[question].correct, source.quiz[question].correct);
                    QCOMPARE(translated.quiz[question].options.size(), source.quiz[question].options.size());
                }
                QVERIFY(translated.quiz.first().prompt != source.quiz.first().prompt);
            } else {
                QCOMPARE(translated.quiz.first().prompt, source.quiz.first().prompt);
            }
        }
        QVERIFY2(bundled.isEmpty(), qPrintable(bundled.join(", ")));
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
        const Course course(":/lessons", "zh-TW");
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
        for (const QString &language : {QString("zh-TW"), QString("en")}) {
            const Course course(":/lessons", language);
            QVERIFY2(course.error().isEmpty(), qPrintable(course.error()));
            for (const auto &lesson : course.lessons()) {
                if (language == "en" && !QFile::exists(":/lessons/en/" + lesson.id + ".md"))
                    continue;
                for (qsizetype i = 0; i < lesson.pages.size(); ++i) {
                    const auto &page = lesson.pages[i];
                    const QString name = language + "/" + lesson.id + "/" + QString::number(i + 1);
                    if (!page.code.isEmpty())
                        QTest::newRow(qPrintable(name)) << page.code << QString(page.shouldFail ? "reject" : "pass");
                    if (!page.starter.isEmpty()) {
                        QTest::newRow(qPrintable(name + "/solution")) << (page.solution + "\n" + page.check) << QString("pass");
                        QTest::newRow(qPrintable(name + "/starter")) << (page.starter + "\n" + page.check) << QString("fail");
                    }
                }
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
