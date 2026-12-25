#include "course.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

namespace {
QByteArray contents(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// A marked blockquote is a reader panel. Keep the Markdown within it intact,
// including quoted blank lines and any read-only fenced example.
QVariantList readingBlocks(const QString &markdown) {
    static const QString chineseMarker = QStringLiteral("> ⚠️ 直覺陷阱");
    static const QString englishMarker = QStringLiteral("> ⚠️ Intuition trap");
    QVariantList blocks;
    QStringList lines;
    bool trap = false;
    bool fenced = false;
    auto flush = [&] {
        const QString text = lines.join('\n').trimmed();
        if (!text.isEmpty())
            blocks.append(QVariantMap{{"text", text}, {"trap", trap}});
        lines.clear();
    };
    for (const QString &line : markdown.split('\n')) {
        if (trap && !line.startsWith('>')) {
            flush();
            trap = false;
        }
        if (!trap && !fenced && (line == chineseMarker || line == englishMarker)) {
            flush();
            trap = true;
            lines << "**" + line.mid(2) + "**";
        } else if (trap) {
            lines << line.mid(line.startsWith("> ") ? 2 : 1);
        } else {
            lines << line;
            if (line.startsWith("```"))
                fenced = !fenced;
        }
    }
    flush();
    return blocks;
}

const QRegularExpression fenceLine("^ {0,3}(`{3,}|~{3,})(.*)$");

QStringList splitPages(const QString &markdown) {
    QStringList pages{QString()};
    QString fence;
    for (const QString &line : markdown.split('\n')) {
        if (fence.isEmpty() && line == "---") {
            pages.append(QString());
            continue;
        }
        const auto match = fenceLine.match(line);
        if (match.hasMatch()) {
            const QString marker = match.captured(1);
            if (fence.isEmpty())
                fence = marker;
            else if (marker.startsWith(fence) && match.captured(2).trimmed().isEmpty())
                fence.clear();
        }
        pages.last() += line + '\n';
    }
    return pages;
}

// One example or exercise per page gives Ctrl+R an unambiguous target.
// Keep other Markdown fences intact, even if they contain an exercise marker.
bool parsePage(const QString &source, Page &page) {
    const QString text = source.trimmed();
    const qsizetype end = text.indexOf('\n');
    if (!text.startsWith("## ") || end < 0)
        return false;
    page.title = text.mid(3, end - 3).trimmed();
    const QString body = text.mid(end + 1).trimmed();
    QStringList before, after, codeLines;
    auto *reading = &before;
    QString fence;
    QString *code = nullptr;
    ProjectFiles *files = nullptr;
    bool cargoExercise = false;
    for (const QString &line : body.split('\n')) {
        const auto match = fenceLine.match(line);
        const QString marker = match.captured(1);
        const QString info = match.captured(2).trimmed();
        if (!fence.isEmpty()) {
            if (marker.size() >= fence.size() && marker.startsWith(fence) && info.isEmpty()) {
                fence.clear();
                if (files) {
                    if (!parseProjectFiles(codeLines, *files))
                        return false;
                    codeLines.clear();
                    files = nullptr;
                    continue;
                }
                if (code) {
                    *code = codeLines.join('\n');
                    codeLines.clear();
                    if (code->trimmed().isEmpty())
                        return false;
                    if (code == &page.code)
                        *code = code->trimmed();
                    code = nullptr;
                    continue;
                }
            } else if (code || files) {
                codeLines << line;
                continue;
            }
        } else if (match.hasMatch()) {
            fence = marker;
            if (info == "rust" || info == "should_fail" || info == "exercise"
                || info == "cargo" || info == "cargo should_fail" || info == "cargo exercise"
                || info == "cargo window") {
                if (!page.code.isEmpty() || !page.starter.isEmpty() || !page.cargo.files.isEmpty())
                    return false;
                if (info.startsWith("cargo")) {
                    files = &page.cargo.files;
                    cargoExercise = info == "cargo exercise";
                    page.cargo.opensWindow = info == "cargo window";
                } else {
                    code = info == "exercise" ? &page.starter : &page.code;
                }
                page.shouldFail = info.endsWith("should_fail");
            } else if (info == "cargo check" || info == "cargo solution") {
                const bool solution = info == "cargo solution";
                files = solution ? &page.cargo.solution : &page.cargo.checks;
                if (!cargoExercise || !files->isEmpty() || (solution && page.cargo.checks.isEmpty()))
                    return false;
            } else if (info == "check" || info == "solution") {
                code = info == "check" ? &page.check : &page.solution;
                if (page.starter.isEmpty() || !code->isEmpty()
                    || (info == "solution" && page.check.isEmpty()))
                    return false;
            }
            if (code || files) {
                reading = &after;
                continue;
            }
        }
        *reading << line;
    }
    if (code || files || (!page.starter.isEmpty() && (page.check.isEmpty() || page.solution.isEmpty())))
        return false;
    if (!page.cargo.files.isEmpty() && !findProjectFile(page.cargo.files, "Cargo.toml"))
        return false;
    if (cargoExercise) {
        if (page.cargo.checks.isEmpty() || page.cargo.solution.isEmpty()
            || !validProjectPaths(page.cargo.files + page.cargo.checks))
            return false;
        for (const auto &file : page.cargo.solution)
            if (!findProjectFile(page.cargo.files, file.path))
                return false;
    }
    page.before = readingBlocks(before.join('\n'));
    page.after = readingBlocks(after.join('\n'));
    return !page.title.isEmpty() && !body.isEmpty();
}

bool parseQuiz(const QString &path, QVector<Question> &quiz) {
    const auto questions = QJsonDocument::fromJson(contents(path)).array();
    if (questions.size() < 3 || questions.size() > 5)
        return false;
    QSet<QString> prompts;
    for (const auto &entry : questions) {
        const auto q = entry.toObject();
        Question question{q.value("prompt").toString(), {}, q.value("correct").toInt(-1),
                          q.value("explanation").toString()};
        for (const auto &option : q.value("options").toArray()) {
            if (option.toString().isEmpty() || question.options.contains(option.toString()))
                return false;
            question.options.append(option.toString());
        }
        if (question.prompt.isEmpty() || prompts.contains(question.prompt) || question.explanation.isEmpty()
            || question.correct < 0 || question.correct >= question.options.size()
            || question.options.size() < 2 || question.options.size() > 4)
            return false;
        prompts.insert(question.prompt);
        quiz.append(std::move(question));
    }
    return true;
}
}

Course::Course(const QString &root, const QString &language) {
    const bool english = language != "zh-TW";
    QVector<Lesson> parsed;
    QSet<QString> ids;
    const QString index = root + "/index.json";
    m_error = index;
    const auto entries = QJsonDocument::fromJson(contents(index)).array();
    if (entries.isEmpty())
        return;
    for (const auto &entry : entries) {
        const auto object = entry.toObject();
        Lesson lesson;
        lesson.id = object.value("id").toString();
        lesson.previousId = object.value("previousId").toString();
        lesson.title = object.value("title").toString();
        static const QRegularExpression slug("^[a-z0-9-]+$");
        if (!slug.match(lesson.id).hasMatch() || ids.contains(lesson.id) || lesson.title.isEmpty())
            return;
        ids.insert(lesson.id);
        const QString base = root + "/" + lesson.id;
        const QString englishBase = root + "/en/" + lesson.id;
        m_error = base + ".md";
        // The outline is translated ahead of the lessons, so an English
        // title shows even while the lesson text still falls back.
        if (english) {
            if (const QString title = object.value("title_en").toString(); !title.isEmpty())
                lesson.title = title;
            if (QFile::exists(englishBase + ".md"))
                m_error = englishBase + ".md";
        }
        const QString markdown = QString::fromUtf8(contents(m_error)).replace("\r\n", "\n");
        for (const QString &source : splitPages(markdown)) {
            Page page;
            if (!parsePage(source, page))
                return;
            lesson.pages.append(std::move(page));
        }
        m_error = base + ".json";
        if (!parseQuiz(m_error, lesson.quiz))
            return;
        const QString translatedQuiz = englishBase + ".json";
        if (english && QFile::exists(translatedQuiz)) {
            m_error = translatedQuiz;
            lesson.sourceQuiz = std::move(lesson.quiz);
            if (!parseQuiz(m_error, lesson.quiz) || lesson.quiz.size() != lesson.sourceQuiz.size())
                return;
            for (qsizetype i = 0; i < lesson.quiz.size(); ++i)
                if (lesson.quiz[i].correct != lesson.sourceQuiz[i].correct
                    || lesson.quiz[i].options.size() != lesson.sourceQuiz[i].options.size())
                    return;
        }
        parsed.append(std::move(lesson));
    }
    m_lessons = std::move(parsed);
    m_error.clear();
}
