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
    auto matches = fence.globalMatch(body);
    if (matches.hasNext()) {
        const auto match = matches.next();
        page.before = body.left(match.capturedStart()).trimmed();
        page.code = match.captured(2).trimmed();
        page.after = body.mid(match.capturedEnd()).trimmed();
        page.shouldFail = match.captured(1) == "should_fail";
        if (page.code.isEmpty() || matches.hasNext())
            return false;
    } else {
        page.before = body;
    }
    return !page.title.isEmpty() && !body.isEmpty()
        && !page.before.contains("```rust") && !page.before.contains("```should_fail")
        && !page.after.contains("```rust") && !page.after.contains("```should_fail");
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
