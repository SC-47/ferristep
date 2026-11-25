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
    static const QString marker = QStringLiteral("> ⚠️ 直覺陷阱");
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
        if (!trap && !fenced && line == marker) {
            flush();
            trap = true;
            lines << "**" + marker.mid(2) + "**";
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

// One example per page gives Ctrl+R an unambiguous target. Other Markdown
// fences (including memory diagrams) stay in the surrounding document.
bool parsePage(const QString &source, Page &page) {
    const QString text = source.trimmed();
    const qsizetype end = text.indexOf('\n');
    if (!text.startsWith("## ") || end < 0)
        return false;
    page.title = text.mid(3, end - 3).trimmed();
    QString body = text.mid(end + 1).trimmed();
    static const QRegularExpression fence("^```(rust|should_fail)\\n(.*?)^```[ \\t]*$",
        QRegularExpression::MultilineOption | QRegularExpression::DotMatchesEverythingOption);
    QString before = body;
    QString after;
    auto matches = fence.globalMatch(body);
    if (matches.hasNext()) {
        const auto match = matches.next();
        before = body.left(match.capturedStart()).trimmed();
        page.code = match.captured(2).trimmed();
        after = body.mid(match.capturedEnd()).trimmed();
        page.shouldFail = match.captured(1) == "should_fail";
        if (page.code.isEmpty() || matches.hasNext())
            return false;
    }
    if (before.contains("```rust") || before.contains("```should_fail")
        || after.contains("```rust") || after.contains("```should_fail"))
        return false;
    page.before = readingBlocks(before);
    page.after = readingBlocks(after);
    return !page.title.isEmpty() && !body.isEmpty();
}
}

Course::Course(const QString &root) {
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
        m_error = base + ".md";
        const QString markdown = QString::fromUtf8(contents(m_error)).replace("\r\n", "\n");
        for (const QString &source : markdown.split("\n---\n")) {
            Page page;
            if (!parsePage(source, page))
                return;
            lesson.pages.append(page);
        }
        m_error = base + ".json";
        const auto questions = QJsonDocument::fromJson(contents(m_error)).array();
        if (questions.size() < 3 || questions.size() > 5)
            return;
        QSet<QString> prompts;
        for (const auto &entry : questions) {
            const auto q = entry.toObject();
            Question question{q.value("prompt").toString(), {}, q.value("correct").toInt(-1),
                              q.value("explanation").toString()};
            for (const auto &option : q.value("options").toArray()) {
                if (option.toString().isEmpty() || question.options.contains(option.toString()))
                    return;
                question.options.append(option.toString());
            }
            if (question.prompt.isEmpty() || prompts.contains(question.prompt) || question.explanation.isEmpty()
                || question.correct < 0 || question.correct >= question.options.size()
                || question.options.size() < 2 || question.options.size() > 4)
                return;
            prompts.insert(question.prompt);
            lesson.quiz.append(question);
        }
        parsed.append(lesson);
    }
    m_lessons = parsed;
    m_error.clear();
}
