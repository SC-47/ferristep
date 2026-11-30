#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "theme.h"
#include "translator.h"

namespace {

bool write(const QString &path, const QByteArray &contents) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
}

int lessonIndex(const Course &course, const QString &id) {
    for (int i = 0; i < course.lessons().size(); ++i)
        if (course.lessons()[i].id == id)
            return i;
    return -1;
}

int lines(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll().count('\n') : 0;
}

// The window's item with this objectName. What a Repeater, ListView or Loader
// makes isn't a QObject child of the window, so findChild never finds it; walk
// the items instead. Popups aren't items: find those with findChild.
QQuickItem *item(QQuickItem *from, const QString &name) {
    for (auto *child : from->childItems()) {
        if (child->objectName() == name)
            return child;
        if (auto *found = item(child, name))
            return found;
    }
    return nullptr;
}

QPoint textPosition(QQuickItem *edit, int position) {
    QRectF cursor;
    QMetaObject::invokeMethod(edit, "positionToRectangle", Q_RETURN_ARG(QRectF, cursor),
                              Q_ARG(int, position));
    return edit->mapToScene(cursor.center()).toPoint();
}

void dragText(QQuickWindow *window, QQuickItem *edit, int start, int end) {
    const QPoint from = textPosition(edit, start);
    const QPoint to = textPosition(edit, end);
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, from);
    QTest::mouseMove(window, to);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, to);
}

// A hyprctl that answers with response.json beside it and counts its calls.
QString fakeHyprctl(const QString &directory) {
    const QString command = directory + "/hyprctl";
    write(command, "#!/bin/bash\necho >> '" + directory.toUtf8() + "/calls'\ncat '" + directory.toUtf8()
                       + "/response.json'\n");
    QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    return command;
}

QJsonObject readCatalog(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}

// The placeholders in a text, sorted: %1 to %99, and the count (%n, %Ln).
QStringList placeholders(const QString &text) {
    static const QRegularExpression placeholder("%L?(?:[1-9][0-9]?|n)");
    QStringList found;
    for (auto it = placeholder.globalMatch(text); it.hasNext();)
        found << it.next().captured();
    found.sort();
    return found;
}

// Every text the sources hand to qsTr() or tr(), and whether a call passes it
// a count. It walks the code a token at a time, so a string never hides a
// comment or the other way round, C++'s adjacent literals join, and QML's
// single quotes count. A text that isn't a literal can't be in a catalog.
QMap<QString, bool> translatables(const QString &folder, QStringList *problems) {
    QMap<QString, bool> found;
    for (const QFileInfo &info : QDir(folder).entryInfoList({"*.qml", "*.js", "*.cpp", "*.h"}, QDir::Files)) {
        QFile file(info.filePath());
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QString code = QString::fromUtf8(file.readAll());
        qsizetype i = 0;
        auto literal = [&](QString *text) {
            const QChar quote = code[i++];
            for (; i < code.size() && code[i] != quote; ++i) {
                if (code[i] == '\\' && i + 1 < code.size()) {
                    const QChar escaped = code[++i];
                    const int digits = escaped == 'u' ? 4 : escaped == 'x' ? 2 : 0;
                    bool hex = false;
                    const ushort unit = code.mid(i + 1, digits).toUShort(&hex, 16);
                    if (digits && hex) {
                        *text += QChar(unit);
                        i += digits;
                    } else {
                        *text += escaped == 'n' ? QChar('\n') : escaped == 't' ? QChar('\t') : escaped;
                    }
                } else {
                    *text += code[i];
                }
            }
            ++i;
        };
        auto skipSpace = [&] {
            while (i < code.size() && code[i].isSpace())
                ++i;
        };
        while (i < code.size()) {
            const QChar c = code[i];
            if (code.mid(i, 2) == "//") {
                i = code.indexOf('\n', i);
                if (i < 0)
                    break;
            } else if (code.mid(i, 2) == "/*") {
                i = code.indexOf("*/", i + 2);
                if (i < 0)
                    break;
                i += 2;
            } else if (c == '"' || c == '\'') {
                QString skipped;
                literal(&skipped);
            } else if (c.isLetter() || c == '_') {
                const qsizetype start = i;
                while (i < code.size() && (code[i].isLetterOrNumber() || code[i] == '_'))
                    ++i;
                const QString word = code.mid(start, i - start);
                skipSpace();
                if ((word != "qsTr" && word != "tr") || i >= code.size() || code[i] != '(')
                    continue;
                ++i;
                skipSpace();
                if (i >= code.size() || (code[i] != '"' && code[i] != '\'')) {
                    *problems << info.fileName() + ": not a literal: " + code.mid(start, 40);
                    continue;
                }
                QString text;
                do {
                    literal(&text);
                    skipSpace();
                } while (i < code.size() && code[i] == '"');
                // The arguments after the text, to the call's closing parenthesis.
                int depth = 0, commas = 0;
                while (i < code.size()) {
                    const QChar d = code[i];
                    if (d == '"' || d == '\'') {
                        QString skipped;
                        literal(&skipped);
                        continue;
                    }
                    if (d == '(' || d == '[' || d == '{')
                        ++depth;
                    else if ((d == ')' || d == ']' || d == '}') && depth-- == 0)
                        break;
                    else if (d == ',' && depth == 0)
                        ++commas;
                    ++i;
                }
                found[text] = found.value(text) || commas >= 2;
            } else {
                ++i;
            }
        }
    }
    return found;
}

} // namespace

class FerristepTests : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { QQuickStyle::setStyle("Material"); }

    void quizProgressRoundTrip() {
        QTemporaryDir dir;
        Backend reader(dir.path());
        Course course;
        reader.openLesson(3);
        const int first = reader.readingPages();
        reader.openPage(first);
        reader.choose(0);
        reader.advance();
        QVERIFY(reader.checked());
        QVERIFY(!reader.correct());
        QCOMPARE(reader.completed().size(), 0);
        Backend other(dir.path());
        QCOMPARE(other.lesson(), 3);
        QCOMPARE(other.page(), first);
        QCOMPARE(other.selected(), 0);
        QVERIFY(other.checked());
        for (const auto &q : course.lessons()[3].quiz) {
            reader.choose(q.correct);
            reader.advance();
            QVERIFY(reader.correct());
            reader.advance();
        }
        QCOMPARE(reader.lesson(), 4);
        // A stale window must not overwrite the pass with an earlier guess.
        other.choose(0);
        other.advance();
        QVERIFY(other.correct());
        Backend restored(dir.path());
        QCOMPARE(restored.completed(), QStringList{course.lessons()[3].title});
        QCOMPARE(restored.lesson(), 3);
        QVERIFY(restored.correct());
        QFile file(dir.filePath("progress.json"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(QJsonDocument::fromJson(file.readAll()).object()["completed"].toArray().first().toString(),
                 course.lessons()[3].id);
    }

    void retiredLessonProgressIsDropped_data() {
        QTest::addColumn<int>("version");
        QTest::addColumn<QString>("retiredId");
        QTest::newRow("part one") << 3 << QString("04-basics");
        QTest::newRow("v1 ownership") << 1 << QString("03-ownership");
        QTest::newRow("v2 ownership") << 2 << QString("06-ownership");
        QTest::newRow("memory") << 3 << QString("05-memory");
        QTest::newRow("ownership") << 3 << QString("06-ownership");
        QTest::newRow("borrow") << 3 << QString("07-borrow");
        QTest::newRow("slices") << 3 << QString("08-slices");
        QTest::newRow("v1 structs") << 1 << QString("06-structs");
        QTest::newRow("v1 enums") << 1 << QString("07-enums");
        QTest::newRow("v1 collections") << 1 << QString("09-collections");
        QTest::newRow("v1 errors") << 1 << QString("10-errors");
        QTest::newRow("v1 closures") << 1 << QString("13-closures");
        QTest::newRow("v2 structs") << 2 << QString("09-structs");
        QTest::newRow("structs") << 3 << QString("09-structs");
        QTest::newRow("enums") << 3 << QString("10-enums");
        QTest::newRow("collections") << 3 << QString("12-collections");
        QTest::newRow("errors") << 3 << QString("13-errors");
        QTest::newRow("closures") << 3 << QString("16-closures");
        QTest::newRow("v1 modules") << 1 << QString("08-modules");
        QTest::newRow("v2 modules") << 2 << QString("11-modules");
        QTest::newRow("v3 modules") << 3 << QString("11-modules");
        QTest::newRow("v1 traits") << 1 << QString("11-traits");
        QTest::newRow("v2 traits") << 2 << QString("14-traits");
        QTest::newRow("v3 traits") << 3 << QString("14-traits");
        QTest::newRow("v1 lifetimes") << 1 << QString("12-lifetimes");
        QTest::newRow("v2 lifetimes") << 2 << QString("15-lifetimes");
        QTest::newRow("v3 lifetimes") << 3 << QString("15-lifetimes");
        QTest::newRow("v1 pointers") << 1 << QString("14-pointers");
        QTest::newRow("v2 pointers") << 2 << QString("17-pointers");
        QTest::newRow("v3 pointers") << 3 << QString("17-pointers");
        QTest::newRow("v1 threads") << 1 << QString("15-threads");
        QTest::newRow("v2 threads") << 2 << QString("18-threads");
        QTest::newRow("v3 threads") << 3 << QString("18-threads");
        QTest::newRow("v1 advanced") << 1 << QString("16-advanced");
        QTest::newRow("v2 advanced") << 2 << QString("19-advanced");
        QTest::newRow("v3 advanced") << 3 << QString("19-advanced");
        QTest::newRow("v1 field guide") << 1 << QString("17-field-guide");
        QTest::newRow("v2 field guide") << 2 << QString("20-field-guide");
        QTest::newRow("v3 field guide") << 3 << QString("20-field-guide");
    }

    void retiredLessonProgressIsDropped() {
        QFETCH(int, version);
        QFETCH(QString, retiredId);
        QTemporaryDir dir;
        const QString path = dir.filePath("progress.json");
        const Course course(":/lessons", "zh-TW");
        const int ownership = lessonIndex(course, "09-ownership");
        QVERIFY(ownership >= 0);
        const auto &lesson = course.lessons()[ownership];
        QJsonObject savedAnswers;
        for (const auto &q : lesson.quiz)
            savedAnswers.insert(q.prompt, q.options[q.correct]);
        const QJsonObject old{{"version", version}, {"lastLesson", retiredId}, {"page", 4},
                              {"answers", QJsonObject{{retiredId, QJsonObject{{"old", "answer"}}},
                                                      {lesson.id, savedAnswers}}},
                              {"exercises", QJsonObject{{retiredId, QJsonObject{{"0", true}}}}},
                              {"completed", QJsonArray{retiredId, lesson.id}}};
        QVERIFY(write(path, QJsonDocument(old).toJson()));

        QVERIFY(write(dir.filePath("language"), "zh-TW\n"));
        Translator translator(dir.filePath("language"));
        Backend reader(dir.path(), nullptr, ":/lessons", &translator);
        QVERIFY(reader.progressError().isEmpty());
        QCOMPARE(reader.lesson(), 0);
        QCOMPARE(reader.page(), 0);
        QCOMPARE(reader.completed(), QStringList{lesson.title});
        reader.openLesson(ownership);
        const auto progress = readCatalog(path);
        QCOMPARE(progress.value("answers").toObject(), QJsonObject({{lesson.id, savedAnswers}}));
        QVERIFY(progress.value("exercises").toObject().isEmpty());
        QCOMPARE(progress.value("completed").toArray(), QJsonArray{lesson.id});
    }

    void exerciseProgressRoundTrip() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Backend reader(dir.path());
        const int functions = lessonIndex(Course(), "06-functions");
        QVERIFY(functions >= 0);
        reader.openLesson(functions);
        const int exercise = reader.readingPages() - 1;
        reader.openPage(exercise);
        QVERIFY(reader.reading().value("exercise").toBool());
        const QString starter = reader.exerciseCode();
        QVERIFY(starter.contains("todo!()"));
        QVERIFY(reader.exerciseSolution().isEmpty());
        QVERIFY(!reader.exercisePassed());

        reader.setExerciseCode("");
        Backend emptyDraft(dir.path());
        QCOMPARE(emptyDraft.exerciseCode(), QString());
        reader.resetExercise();
        QCOMPARE(reader.exerciseCode(), starter);
        Backend reset(dir.path());
        QCOMPARE(reset.exerciseCode(), starter);

        reader.setExerciseCode("not valid Rust!");
        reader.runExample();
        QTRY_COMPARE_WITH_TIMEOUT(reader.runner()->status(), QString("error"), 30000);
        QVERIFY(reader.runner()->output().contains("error"));
        QVERIFY(!reader.exercisePassed());
        Backend attempted(dir.path());
        QCOMPARE(attempted.exerciseCode(), QString("not valid Rust!"));
        QVERIFY(!attempted.exerciseSolution().isEmpty());

        const QString solution = reader.exerciseSolution() + "\n// My answer\n";
        reader.setExerciseCode(solution);
        reader.runExample();
        reader.openPage(0);
        QTRY_COMPARE_WITH_TIMEOUT(reader.runner()->status(), QString("done"), 30000);
        QCOMPARE(reader.page(), 0);
        QVERIFY(!reader.exercisePassed());
        Backend passed(dir.path());
        QCOMPARE(passed.page(), 0);
        passed.openPage(exercise);
        QCOMPARE(passed.exerciseCode(), solution);
        QVERIFY(passed.exercisePassed());
        passed.resetExercise();
        QCOMPARE(passed.exerciseCode(), starter);
        QVERIFY(passed.exercisePassed());
    }

    void runAndRejectExamplesAsynchronously() {
        QTemporaryDir dir;
        QVERIFY(write(dir.filePath("language"), "zh-TW\n"));
        Translator translator(dir.filePath("language"));
        Backend reader(dir.path(), nullptr, ":/lessons", &translator);
        const Course course;
        const int ownership = lessonIndex(course, "09-ownership");
        const int borrowing = lessonIndex(course, "10-borrowing");
        const int errors = lessonIndex(course, "07-errors");
        QVERIFY(ownership >= 0 && borrowing >= 0 && errors >= 0);
        reader.runExample();
        QVERIFY(reader.runner()->busy());
        reader.openLesson(ownership);
        QCOMPARE(reader.runner()->lesson(), 0);
        QTRY_COMPARE_WITH_TIMEOUT(reader.runner()->status(), QString("done"), 30000);
        QCOMPARE(reader.runner()->output().trimmed(), QString("冒險開始\n遇見第一隻怪"));
        reader.openPage(1);
        reader.runExample();
        QTRY_COMPARE_WITH_TIMEOUT(reader.runner()->status(), QString("rejected"), 30000);
        QVERIFY(reader.runner()->output().contains("E0382"));
        reader.openLesson(borrowing);
        reader.openPage(2);
        reader.runExample();
        QTRY_COMPARE_WITH_TIMEOUT(reader.runner()->status(), QString("rejected"), 30000);
        QVERIFY(reader.runner()->output().contains("E0502"));
        reader.openLesson(errors);
        reader.runExample();
        QTRY_COMPARE_WITH_TIMEOUT(reader.runner()->status(), QString("rejected"), 30000);
        QVERIFY(reader.runner()->output().contains("E0308"));
    }

    void corruptProgressSurvivesNavigation() {
        QTemporaryDir dir;
        const auto path = dir.filePath("progress.json");
        QVERIFY(write(path, "{incomplete"));
        Backend reader(dir.path());
        QVERIFY(!reader.progressError().isEmpty());
        reader.openLesson(1);
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("{incomplete"));
    }

    void themeFallsBack() {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QColor("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QColor("black"));
        QVERIFY(!theme.light());
        QCOMPARE(theme.radius(), 0);
    }

    void readerTextFollowsDesktopSize() {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.textSize(), 12);
        QVERIFY(QDir(dir.path()).mkpath("config"));
        QVERIFY(write(dir.filePath("config/shell.toml"), "[font]\nbase-size = 20 # large\n"));
        QTRY_COMPARE(theme.textSize(), 20);
    }

    void themeReadsThePalette() {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath("theme"));
        QVERIFY(write(dir.path() + "/theme/colors.toml", "mode = \"light\"\n"
                                                         "theme_type = \"dark\"\n"
                                                         "accent = \"#112233\"\n"
                                                         "bg = #fafafa # paper\n"
                                                         "foreground = '#202020'\n"
                                                         "color1 = \"#aa0000\"\n"));

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QColor("#112233"));
        QCOMPARE(theme.accentForeground(), QColor("white"));
        QCOMPARE(theme.background(), QColor("#fafafa"));
        QCOMPARE(theme.foreground(), QColor("#202020"));
        QCOMPARE(theme.colors().value("red").value<QColor>(), QColor("#aa0000"));
        QVERIFY(theme.light());
    }

    void themeAsksHyprlandAgainOnlyWhenItReloads() {
        // The fake Hyprland lives outside the theme directory, whose changes
        // the Theme also follows.
        QTemporaryDir dir, hypr;
        const QString command = fakeHyprctl(hypr.path());
        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":4}"));
        QLocalServer events;
        QVERIFY(events.listen(hypr.filePath("events.sock")));

        // Once on start, and once more when the event socket connects.
        Theme theme(dir.path(), nullptr, command, events.fullServerName());
        QTRY_VERIFY(events.hasPendingConnections());
        QLocalSocket *hyprland = events.nextPendingConnection();
        QTRY_COMPARE(lines(hypr.filePath("calls")), 2);
        QTRY_COMPARE(theme.radius(), 4);

        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":10}"));
        QTest::qWait(300);
        QCOMPARE(lines(hypr.filePath("calls")), 2);
        // Events arrive in pieces; only a whole configreloaded line counts.
        hyprland->write("activewindow>>kitty,~\nconfigrel");
        hyprland->flush();
        QTest::qWait(100);
        QCOMPARE(lines(hypr.filePath("calls")), 2);
        hyprland->write("oaded>>\n");
        QTRY_COMPARE(theme.radius(), 10);
        QCOMPARE(lines(hypr.filePath("calls")), 3);
    }

    void themeReachesHyprlandOnceItListens() {
        QTemporaryDir dir, hypr;
        const QString command = fakeHyprctl(hypr.path());
        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":4}"));
        Theme theme(dir.path(), nullptr, command, hypr.filePath("events.sock"));
        QTRY_COMPARE(theme.radius(), 4);

        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":8}"));
        QLocalServer events;
        QVERIFY(events.listen(hypr.filePath("events.sock")));
        QTRY_VERIFY_WITH_TIMEOUT(events.hasPendingConnections(), 5000);
        QTRY_COMPARE(theme.radius(), 8);
    }

    void translatorFallsBackToEnglish() {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "pt-BR\n"));
        QVERIFY(write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})"));
        QVERIFY(write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorSeesAFirstPick() {
        // Before the first pick there is no ~/.config/omarchy to watch.
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/zh-TW.json", R"({"Save": "儲存"})"));
        Translator translator(dir.path() + "/omarchy/language", dir.path());
        QVERIFY(QDir(dir.path()).mkpath("omarchy"));
        QVERIFY(write(dir.path() + "/omarchy/language", "zh-TW\n"));
        QTRY_COMPARE(translator.translate("Main", "Save"), QString("儲存"));
    }

    void switchingLanguageKeepsQuizAndExerciseProgress() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath("course/en"));
        const QString root = dir.filePath("course");
        QVERIFY(write(root + "/index.json", R"([{"id":"demo","title":"中文版","title_en":"English"}])"));
        const QByteArray exercise = "\n\nTry this.\n\n"
            "```exercise\nfn demo() { todo!() }\n```\n"
            "```check\nfn main() { demo(); }\n```\n"
            "```solution\nfn demo() {}\n```\n";
        QVERIFY(write(root + "/demo.md", "## 中文頁" + exercise));
        QVERIFY(write(root + "/en/demo.md", "## English page" + exercise));
        QVERIFY(write(root + "/demo.json", R"([
            {"prompt":"一","options":["甲","乙"],"correct":0,"explanation":"甲"},
            {"prompt":"二","options":["甲","乙"],"correct":1,"explanation":"乙"},
            {"prompt":"三","options":["甲","乙"],"correct":0,"explanation":"甲"}
        ])"));
        QVERIFY(write(root + "/en/demo.json", R"([
            {"prompt":"One","options":["A","B"],"correct":0,"explanation":"A"},
            {"prompt":"Two","options":["A","B"],"correct":1,"explanation":"B"},
            {"prompt":"Three","options":["A","B"],"correct":0,"explanation":"A"}
        ])"));
        const QString language = dir.filePath("language");
        QVERIFY(write(language, "zh-TW\n"));
        Translator translator(language);
        Backend reader(dir.filePath("progress"), nullptr, root, &translator);
        QCOMPARE(reader.titles(), QStringList{"中文版"});
        const QString draft = "fn demo() { /* draft */ }";
        reader.setExerciseCode(draft);
        reader.openPage(reader.readingPages());
        reader.choose(0);
        reader.advance();
        QVERIFY(reader.correct());
        reader.advance();
        reader.choose(0);
        reader.advance();
        QVERIFY(reader.checked());
        QVERIFY(!reader.correct());

        QVERIFY(write(language, "en\n"));
        QTRY_COMPARE(reader.titles(), QStringList{"English"});
        QCOMPARE(reader.page(), 2);
        QCOMPARE(reader.question().value("prompt").toString(), QString("Two"));
        QCOMPARE(reader.selected(), 0);
        QVERIFY(reader.checked());
        QVERIFY(!reader.correct());
        reader.choose(1);
        reader.advance();
        reader.advance();
        reader.choose(0);
        reader.advance();
        QCOMPARE(reader.completed(), QStringList{"English"});
        reader.openPage(0);
        QCOMPARE(reader.reading().value("title").toString(), QString("English page"));
        QCOMPARE(reader.exerciseCode(), draft);

        QVERIFY(write(language, "zh-TW\n"));
        QTRY_COMPARE(reader.titles(), QStringList{"中文版"});
        QCOMPARE(reader.completed(), QStringList{"中文版"});
        QCOMPARE(reader.exerciseCode(), draft);
        Backend reopened(dir.filePath("progress"), nullptr, root, &translator);
        QCOMPARE(reopened.completed(), QStringList{"中文版"});
        QCOMPARE(reopened.exerciseCode(), draft);
    }

    void translatorPicksPluralForms() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "ru\n"));
        QVERIFY(write(dir.path() + "/en.json", R"({"%n clips": {"one": "%n clip", "other": "%n clips"},
                                                   "%n files": {"one": "%n file", "other": "%n files"}})"));
        QVERIFY(write(dir.path() + "/ru.json", R"({"%n clips": {"one": "%n клип", "few": "%n клипа", "many": "%n клипов", "other": "%n клипа"}})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 21), QString("%n клип"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 22), QString("%n клипа"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 25), QString("%n клипов"));
        // An untranslated counted string falls back to English, with English rules.
        QCOMPARE(translator.translate("Main", "%n files", nullptr, 21), QString("%n files"));
    }

    void englishCatalogListsEveryString() {
        // en.json is what translators work from: every text the sources
        // translate is in it, as itself or, when counted, as its English
        // plural forms, and nothing else is.
        const QString sources = QFileInfo(QFINDTESTDATA("../src/Main.qml")).absolutePath();
        QStringList problems;
        const QMap<QString, bool> used = translatables(sources, &problems);
        const QJsonObject english = readCatalog(sources + "/i18n/en.json");
        for (auto it = used.begin(); it != used.end(); ++it) {
            const QJsonValue value = english.value(it.key());
            if (value.isUndefined())
                problems << "missing from en.json: " + it.key();
            else if (it.value() && (value.toObject().keys() != QStringList{"one", "other"}
                                    || value.toObject().value("other").toString() != it.key()))
                problems << "counted, so needs its one and other forms: " + it.key();
            else if (!it.value() && value.toString() != it.key())
                problems << "should be itself: " + it.key();
        }
        for (const QString &key : english.keys())
            if (!used.contains(key))
                problems << "in en.json but no source translates it: " + key;
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void catalogsMatchTheEnglishOne() {
        // A catalog may lack a string (it shows in English meanwhile), but what
        // it has translates something in en.json, with the same placeholders,
        // and a counted string has every form its language uses.
        const QString folder = QFileInfo(QFINDTESTDATA("../src/i18n/en.json")).absolutePath();
        const QJsonObject english = readCatalog(folder + "/en.json");
        QStringList problems;
        for (const QFileInfo &file : QDir(folder).entryInfoList({"*.json"}, QDir::Files)) {
            const QString code = file.completeBaseName();
            const QJsonObject catalog = readCatalog(file.filePath());
            if (catalog.isEmpty())
                problems << code + ": not a JSON object, or empty";
            // Some languages reach a form only at a million ("many" in French).
            QSet<QString> categories{"other", Translator::pluralCategory(code, 1000000)};
            for (long long n = 0; n <= 1000; ++n)
                categories << Translator::pluralCategory(code, n);
            for (auto it = catalog.begin(); it != catalog.end(); ++it) {
                const QString where = code + ": " + it.key() + ": ";
                const QJsonValue source = english.value(it.key());
                if (source.isUndefined()) {
                    problems << where + "not in en.json";
                } else if (source.isString()) {
                    if (!it.value().isString() || it.value().toString().isEmpty())
                        problems << where + "needs a translation";
                    else if (placeholders(it.value().toString()) != placeholders(it.key()))
                        problems << where + "has other placeholders than the English";
                } else {
                    const QJsonObject forms = it.value().toObject();
                    const QStringList wanted = placeholders(source.toObject().value("other").toString());
                    for (const QString &category : categories)
                        if (forms.value(category).toString().isEmpty())
                            problems << where + "needs its " + category + " form";
                    // A form other than "other" may say its number in words.
                    for (auto form = forms.begin(); form != forms.end(); ++form) {
                        const QStringList has = placeholders(form.value().toString());
                        QStringList needed = wanted;
                        if (form.key() != "other")
                            needed.removeIf([&](const QString &p) { return p.endsWith('n') && !has.contains(p); });
                        if (has != needed)
                            problems << where + form.key() + " has other placeholders than the English";
                    }
                }
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void cargoExerciseEditsAndChecksMultipleFiles() {
        QTest::failOnWarning(QRegularExpression(".*"));
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(write(dir.filePath("language"), "zh-TW\n"));
        Translator translator(dir.filePath("language"));
        QCoreApplication::installTranslator(&translator);
        Theme theme(dir.path());
        const auto offline = qgetenv("CARGO_NET_OFFLINE");
        const auto restore = qScopeGuard([&] {
            offline.isNull() ? qunsetenv("CARGO_NET_OFFLINE") : qputenv("CARGO_NET_OFFLINE", offline);
        });
        qputenv("CARGO_NET_OFFLINE", "true");
        const QString fixture = QStringLiteral(CARGO_FIXTURE_DIR);
        Backend backend(dir.filePath("data"), nullptr, fixture);
        QCOMPARE(backend.courseError(), QString());
        QVERIFY(backend.runner()->cargoAvailable());

        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("translator", &translator);
        engine.rootContext()->setContextProperty("theme", &theme);
        engine.rootContext()->setContextProperty("backend", &backend);
        engine.load(QUrl("qrc:/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        auto *selector = item(window->contentItem(), "projectFileSelector");
        auto *editor = item(window->contentItem(), "exerciseEditor");
        auto *program = item(window->contentItem(), "exampleCode");
        QVERIFY(selector && selector->isVisible() && editor && editor->isVisible() && program);
        QCOMPARE(selector->property("currentText").toString(), QString("src/lib.rs"));
        QCOMPARE(selector->property("count").toInt(), 3);
        QCOMPARE(backend.exerciseSolution(), QString());

        auto select = [&](int index) {
            selector->forceActiveFocus();
            const int current = selector->property("currentIndex").toInt();
            for (int i = 0; i < std::abs(index - current); ++i)
                QTest::keyClick(window, index > current ? Qt::Key_Down : Qt::Key_Up);
        };
        select(0);
        QCOMPARE(selector->property("currentText").toString(), QString("Cargo.toml"));
        QVERIFY(program->isVisible());
        QVERIFY(!editor->isVisible());
        QVERIFY(program->property("text").toString().startsWith("[package]"));
        select(1);

        QTest::keyClick(window, Qt::Key_R, Qt::ControlModifier);
        QTRY_COMPARE_WITH_TIMEOUT(backend.runner()->status(), QString("error"), 30000);
        auto *guide = item(window->contentItem(), "outputGuide");
        auto *explanation = guide ? item(guide, "outputExplanation") : nullptr;
        QVERIFY(explanation);
        QCOMPARE(explanation->property("text").toString(), QString("Cargo 測試結果：0 項通過，1 項失敗。"));

        const QString lib = backend.exerciseSolution();
        QVERIFY(!lib.isEmpty());
        auto edit = [&](const QString &code) {
            editor->forceActiveFocus();
            QGuiApplication::clipboard()->setText(code);
            QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
            QTest::keyClick(window, Qt::Key_V, Qt::ControlModifier);
            QCOMPARE(backend.exerciseCode(), code);
        };
        edit(lib);
        select(2);
        QCOMPARE(selector->property("currentText").toString(), QString("src/stride.rs"));
        const QString stride = backend.exerciseSolution();
        QVERIFY(!stride.isEmpty() && stride != lib);
        edit(stride);
        select(1);
        QCOMPARE(editor->property("text").toString(), lib);

        QTest::keyClick(window, Qt::Key_R, Qt::ControlModifier);
        QTRY_COMPARE_WITH_TIMEOUT(backend.runner()->status(), QString("done"), 30000);
        QVERIFY(backend.exercisePassed());

        backend.openPage(1);
        QCOMPARE(selector->property("currentText").toString(), QString("Cargo.toml"));
        backend.openPage(0);
        QCOMPARE(editor->property("text").toString(), lib);
        Backend reopened(dir.filePath("data"), nullptr, fixture);
        QVERIFY(reopened.exercisePassed());
        QCOMPARE(reopened.exerciseCode(), lib);
        reopened.selectProjectFile(2);
        QCOMPARE(reopened.exerciseCode(), stride);
        backend.resetExercise();
        QVERIFY(editor->property("text").toString().contains("+ laps"));
        backend.selectProjectFile(2);
        QVERIFY(editor->property("text").toString().contains("    1"));
    }

    void windowLoadsAndAnswersTheKeyboard() {
        QTest::failOnWarning(QRegularExpression(".*"));
        // A temp language and theme, so the test never depends on the desktop's.
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "zh-TW\n"));
        Translator translator(dir.path() + "/language");
        QCoreApplication::installTranslator(&translator);
        Theme theme(dir.path());
        QTemporaryDir progress;
        Backend backend(progress.path(), nullptr, ":/lessons", &translator);

        QQmlApplicationEngine engine;
        QStringList warnings;
        connect(&engine, &QQmlEngine::warnings, this, [&](const QList<QQmlError> &errors) {
            for (const auto &error : errors)
                warnings << error.toString();
        });
        engine.rootContext()->setContextProperty("translator", &translator);
        engine.rootContext()->setContextProperty("theme", &theme);
        engine.rootContext()->setContextProperty("backend", &backend);
        engine.load(QUrl("qrc:/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        auto *heading = item(window->contentItem(), "pageTitle");
        QVERIFY(heading);
        QCOMPARE(heading->property("text").toString(), QString("先把步驟排好"));
        auto *body = item(window->contentItem(), "readingBlock");
        QVERIFY(body);
        const QString opening = QStringLiteral("你要做一款可愛的冒險遊戲");
        dragText(window, body, 0, opening.size());
        QCOMPARE(body->property("selectedText").toString(), opening);
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(QGuiApplication::clipboard()->text(), opening);
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, textPosition(body, 2));
        QVERIFY(body->hasActiveFocus());
        QTest::keyClick(window, Qt::Key_J);
        QCOMPARE(backend.lesson(), 1);
        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(backend.lesson(), 0);

        backend.openPage(1);
        auto *program = item(window->contentItem(), "exampleCode");
        QVERIFY(program);
        const QString source = backend.reading().value("code").toString();
        QTest::mouseDClick(window, Qt::LeftButton, Qt::NoModifier, textPosition(program, 1));
        QCOMPARE(program->property("selectedText").toString(), QString("fn"));
        dragText(window, program, 0, source.size());
        QCOMPARE(program->property("selectedText").toString(), source);
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(QGuiApplication::clipboard()->text(), source);
        QVERIFY(program->hasActiveFocus());

        QGuiApplication::clipboard()->clear();
        QTest::mouseClick(window, Qt::RightButton, Qt::NoModifier, textPosition(program, 1));
        auto *copyMenu = program->findChild<QObject *>("copyMenu");
        QVERIFY(copyMenu);
        QTRY_VERIFY(copyMenu->property("opened").toBool());
        auto *copyAction = copyMenu->findChild<QQuickItem *>("copyAction");
        QVERIFY(copyAction);
        QVERIFY(copyAction->isEnabled());
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
                          copyAction->mapToScene(copyAction->boundingRect().center()).toPoint());
        QCOMPARE(QGuiApplication::clipboard()->text(), source);
        QTRY_VERIFY(!copyMenu->property("visible").toBool());
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, textPosition(program, 1));

        QTest::keyClick(window, Qt::Key_R, Qt::ControlModifier);
        QTRY_COMPARE_WITH_TIMEOUT(backend.runner()->status(), QString("done"), 30000);
        auto *output = item(window->contentItem(), "exampleOutput");
        auto *readingScroll = item(window->contentItem(), "readingScroll");
        auto *viewport = item(window->contentItem(), "exampleOutputScroll");
        QVERIFY(output);
        QVERIFY(readingScroll);
        QVERIFY(viewport);
        QTRY_VERIFY(readingScroll->contains(readingScroll->mapFromScene(textPosition(output, 0)))
                    && viewport->contains(viewport->mapFromScene(textPosition(output, 0))));
        QTest::mouseDClick(window, Qt::LeftButton, Qt::NoModifier, textPosition(output, 0));
        QCOMPARE(output->property("selectedText").toString(), QString("1"));
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(QGuiApplication::clipboard()->text(), QString("1"));
        QVERIFY(output->hasActiveFocus());
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(QGuiApplication::clipboard()->text(), backend.runner()->output());
        backend.runner()->start(backend.lesson(), backend.page(), R"(fn main() { print!("a\t\u{a0}\r\n  \n"); })");
        QTRY_COMPARE_WITH_TIMEOUT(backend.runner()->status(), QString("done"), 30000);
        output->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(QGuiApplication::clipboard()->text(), backend.runner()->output());
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(backend.lesson(), 1);
        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(backend.lesson(), 0);
        QTest::keyClick(window, Qt::Key_N);
        QCOMPARE(backend.page(), 1);
        QTest::keyClick(window, Qt::Key_P);
        QCOMPARE(backend.page(), 0);
        for (int i = 0; i < backend.readingPages(); ++i)
            QTest::keyClick(window, Qt::Key_Space);
        auto *option = item(window->contentItem(), "quizOptionText");
        QVERIFY(option);
        const QString optionText = backend.question().value("options").toStringList().first();
        dragText(window, option, 0, optionText.size());
        QCOMPARE(option->property("selectedText").toString(), optionText);
        QCOMPARE(backend.selected(), -1);
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, textPosition(option, 2));
        QCOMPARE(backend.selected(), 0);
        option = item(window->contentItem(), "quizOptionText");
        QVERIFY(option);
        QTest::mouseDClick(window, Qt::LeftButton, Qt::NoModifier, textPosition(option, 2));
        const QString word = option->property("selectedText").toString();
        QVERIFY(!word.isEmpty());
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(QGuiApplication::clipboard()->text(), word);
        QTest::keyClick(window, Qt::Key_2);
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(backend.checked());
        QVERIFY(!backend.correct());
        QTest::keyClick(window, Qt::Key_1);
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(backend.correct());
        auto *button = item(window->contentItem(), "primaryButton");
        QVERIFY(button);
        QCOMPARE(button->property("contentItem").value<QQuickItem *>()->property("color").value<QColor>(),
                 theme.accentForeground());

        auto *help = window->findChild<QObject *>("help");
        QTest::keyClick(window, '?');
        QTRY_VERIFY(help->property("opened").toBool());
        QTest::keyClick(window, Qt::Key_J);
        QCOMPARE(backend.lesson(), 0);
        // A Material popup animates out: `opened` drops at once, `visible` after.
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!help->property("visible").toBool());

        const int ownership = lessonIndex(Course(), "09-ownership");
        QVERIFY(ownership >= 0);
        backend.openLesson(ownership);
        backend.openPage(backend.readingPages() - 1);
        auto *editor = item(window->contentItem(), "exerciseEditor");
        auto *reveal = item(window->contentItem(), "revealSolution");
        auto *solution = item(window->contentItem(), "exerciseSolution");
        QVERIFY(editor && editor->isVisible());
        QVERIFY(reveal && !reveal->isEnabled());
        QVERIFY(solution && !solution->isVisible());
        const QString starter = editor->property("text").toString();
        editor->forceActiveFocus();
        editor->setProperty("cursorPosition", starter.size());
        QTest::keyClick(window, Qt::Key_J);
        QCOMPARE(backend.lesson(), ownership);
        QCOMPARE(editor->property("text").toString(), starter + "j");
        QTest::keyClick(window, Qt::Key_Tab);
        QCOMPARE(editor->property("text").toString(), starter + "j    ");
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(QGuiApplication::clipboard()->text(), starter + "j    ");
        backend.resetExercise();
        QCOMPARE(editor->property("text").toString(), starter);
        QTest::keyClick(window, Qt::Key_R, Qt::ControlModifier);
        QTRY_COMPARE_WITH_TIMEOUT(backend.runner()->status(), QString("error"), 30000);
        QVERIFY(backend.runner()->output().contains("panicked at"));
        auto *guide = item(window->contentItem(), "outputGuide");
        QVERIFY(guide && guide->isVisible());
        auto *firstExplanation = item(guide, "outputExplanation");
        QVERIFY(firstExplanation);
        QVERIFY(firstExplanation->property("text").toString().contains("警告（warning）"));
        window->setWidth(680);
        QTRY_VERIFY(viewport->property("contentWidth").toReal() > viewport->width());
        const QString diagnostic = output->property("text").toString();
        const auto underline = diagnostic.indexOf("^^^^");
        QVERIFY(underline >= 0);
        const auto lineEnd = diagnostic.indexOf('\n', underline);
        QVERIFY(lineEnd > underline);
        QCOMPARE(textPosition(output, underline).y(), textPosition(output, lineEnd).y());
        window->setWidth(1140);
        output->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(QGuiApplication::clipboard()->text(), backend.runner()->output());
        QVERIFY(reveal->isEnabled());
        editor->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY(!editor->hasActiveFocus());
        QTest::keyClick(window, Qt::Key_J);
        QCOMPARE(backend.lesson(), ownership + 1);
        backend.openLesson(ownership);
        backend.openPage(backend.readingPages() - 1);
        QVERIFY(!solution->isVisible());
        // The button can sit below the fold when the page's fonts differ (as
        // in CI), so press it through its signal rather than a screen point.
        QVERIFY(QMetaObject::invokeMethod(reveal, "clicked"));
        QVERIFY(solution->isVisible());
        QVERIFY(solution->property("readOnly").toBool());
        solution->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(QGuiApplication::clipboard()->text(), backend.exerciseSolution());

        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join('\n')));
        QCoreApplication::removeTranslator(&translator);
    }
};

QTEST_MAIN(FerristepTests)
#include "ferristep_tests.moc"
