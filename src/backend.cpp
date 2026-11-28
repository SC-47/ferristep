#include "backend.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLockFile>
#include <QSaveFile>
#include <QStandardPaths>

Backend::Backend(const QString &directory, QObject *parent)
    : QObject(parent), m_directory(directory.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) : directory) {
    if (readProgress(m_progress)) {
        const auto id = m_progress.value("lastLesson").toString();
        for (int i = 0; i < m_course.lessons().size(); ++i)
            if (m_course.lessons()[i].id == id) {
                m_lesson = i;
                const int page = m_progress.value("page").toInt();
                if (page >= 0 && page < readingPages() + questionCount())
                    m_page = page;
                break;
            }
    }
    restoreSelection();
    connect(&m_runner, &Runner::changed, this, [this] {
        if (m_runner.status() != "done")
            return;
        const int lesson = m_runner.lesson();
        const int page = m_runner.page();
        if (!m_course.lessons()[lesson].pages[page].starter.isEmpty())
            saveExerciseChange(lesson, page, "passed", true);
    });
}

QStringList Backend::titles() const {
    QStringList result;
    for (const auto &lesson : m_course.lessons())
        result << lesson.title;
    return result;
}

int Backend::readingPages() const {
    return m_course.lessons().isEmpty() ? 0 : m_course.lessons()[m_lesson].pages.size();
}

int Backend::questionCount() const {
    return m_course.lessons().isEmpty() ? 0 : m_course.lessons()[m_lesson].quiz.size();
}

QVariantMap Backend::reading() const {
    if (m_page >= readingPages())
        return {};
    const auto &p = m_course.lessons()[m_lesson].pages[m_page];
    return {{"title", p.title}, {"before", p.before}, {"after", p.after}, {"code", p.code},
            {"shouldFail", p.shouldFail}, {"exercise", !p.starter.isEmpty()}};
}

const Page *Backend::currentExercise() const {
    if (m_page >= readingPages())
        return nullptr;
    const auto &page = m_course.lessons()[m_lesson].pages[m_page];
    return page.starter.isEmpty() ? nullptr : &page;
}

QJsonValue Backend::exerciseValue(const QString &key) const {
    const auto pending = m_exerciseChanges.constFind({m_lesson, m_page});
    if (pending != m_exerciseChanges.cend() && pending->contains(key))
        return pending->value(key);
    return m_progress.value("exercises").toObject()
        .value(m_course.lessons()[m_lesson].id).toObject()
        .value(QString::number(m_page)).toObject().value(key);
}

QString Backend::exerciseCode() const {
    const auto *exercise = currentExercise();
    return exercise ? exerciseValue("code").toString(exercise->starter) : QString();
}

QString Backend::exerciseSolution() const {
    const auto *exercise = currentExercise();
    return exercise && exerciseValue("attempted").toBool() ? exercise->solution : QString();
}

bool Backend::exercisePassed() const {
    return currentExercise() && exerciseValue("passed").toBool();
}

void Backend::saveExerciseChange(int lesson, int page, const QString &key, const QJsonValue &value) {
    m_exerciseChanges[{lesson, page}].insert(key, value);
    persist(false);
    emit changed();
}

void Backend::setExerciseCode(const QString &code) {
    if (currentExercise() && code != exerciseCode())
        saveExerciseChange(m_lesson, m_page, "code", code);
}

void Backend::resetExercise() {
    if (currentExercise())
        saveExerciseChange(m_lesson, m_page, "code", QJsonValue::Null);
}

const Question *Backend::currentQuestion() const {
    const int i = m_page - readingPages();
    if (i < 0 || i >= questionCount())
        return nullptr;
    return &m_course.lessons()[m_lesson].quiz[i];
}

QVariantMap Backend::question() const {
    const auto *q = currentQuestion();
    if (!q)
        return {};
    return {{"prompt", q->prompt}, {"options", q->options}, {"explanation", q->explanation}};
}

bool Backend::passed(const Lesson &lesson, const QJsonObject &answers) const {
    for (const auto &q : lesson.quiz)
        if (answers.value(q.prompt).toString() != q.options[q.correct])
            return false;
    return true;
}

QStringList Backend::completed() const {
    QStringList result;
    const auto answers = m_progress.value("answers").toObject();
    for (const auto &lesson : m_course.lessons())
        if (passed(lesson, answers.value(lesson.id).toObject()))
            result << lesson.title;
    return result;
}

void Backend::restoreSelection() {
    m_selected = -1;
    if (const auto *q = currentQuestion()) {
        const auto answers = m_progress.value("answers").toObject().value(m_course.lessons()[m_lesson].id).toObject();
        m_selected = q->options.indexOf(answers.value(q->prompt).toString());
    }
    m_checked = m_selected >= 0;
}

bool Backend::correct() const {
    const auto *q = currentQuestion();
    return m_checked && q && m_selected == q->correct;
}

void Backend::openLesson(int index) {
    if (index < 0 || index >= m_course.lessons().size())
        return;
    m_lesson = index;
    m_page = 0;
    persist(false);
    restoreSelection();
    emit changed();
}

void Backend::openPage(int index) {
    if (index < 0 || index >= readingPages() + questionCount() || index == m_page)
        return;
    m_page = index;
    persist(false);
    restoreSelection();
    emit changed();
}

void Backend::choose(int index) {
    const auto *q = currentQuestion();
    if (!q || correct() || index < 0 || index >= q->options.size())
        return;
    m_selected = index;
    m_checked = false;
    emit changed();
}

void Backend::advance() {
    if (!currentQuestion()) {
        openPage(m_page + 1);
        return;
    }
    if (!m_checked) {
        if (m_selected >= 0 && persist(true))
            restoreSelection();
        emit changed();
        return;
    }
    if (!correct()) {
        m_selected = -1;
        m_checked = false;
        emit changed();
        return;
    }
    if (m_page + 1 < readingPages() + questionCount()) {
        openPage(m_page + 1);
        return;
    }
    const auto &lesson = m_course.lessons()[m_lesson];
    const auto answers = m_progress.value("answers").toObject().value(lesson.id).toObject();
    for (int i = 0; i < lesson.quiz.size(); ++i) {
        const auto &q = lesson.quiz[i];
        if (answers.value(q.prompt).toString() != q.options[q.correct]) {
            openPage(readingPages() + i);
            return;
        }
    }
    if (m_lesson + 1 < m_course.lessons().size())
        openLesson(m_lesson + 1);
    else
        openPage(0);
}

bool Backend::readProgress(QJsonObject &state) {
    const QString path = QDir(m_directory).filePath("progress.json");
    QFile file(path);
    state = {};
    if (!file.exists())
        return true;
    if (file.open(QIODevice::ReadOnly)) {
        const auto doc = QJsonDocument::fromJson(file.readAll());
        const int version = doc.object().value("version").toInt();
        if (doc.isObject() && version >= 1 && version <= 3 && doc.object().value("answers").isObject()) {
            state = doc.object();
            if (version == 1) {
                // Reading pages and the original questions kept their order.
                // The replacement introduction starts at page zero by default.
                auto answers = state.value("answers").toObject();
                for (const auto &lesson : m_course.lessons()) {
                    if (lesson.previousId.isEmpty())
                        continue;
                    if (state.value("lastLesson").toString() == lesson.previousId)
                        state.insert("lastLesson", lesson.id);
                    if (answers.contains(lesson.previousId))
                        answers.insert(lesson.id, answers.take(lesson.previousId));
                }
                state.insert("answers", answers);
            }
            // The exercise now sits between the third ownership page and its quiz.
            if (version < 3 && state.value("lastLesson").toString() == "06-ownership"
                && state.value("page").toInt() >= 3)
                state.insert("page", state.value("page").toInt() + 1);

            const auto answers = state.value("answers").toObject();
            const auto exercises = state.value("exercises").toObject();
            QJsonObject activeAnswers, activeExercises;
            for (const auto &lesson : m_course.lessons()) {
                if (answers.contains(lesson.id))
                    activeAnswers.insert(lesson.id, answers.value(lesson.id));
                if (exercises.contains(lesson.id))
                    activeExercises.insert(lesson.id, exercises.value(lesson.id));
            }
            state.insert("answers", activeAnswers);
            state.insert("exercises", activeExercises);
            return true;
        }
    }
    m_progressError = path;
    return false;
}

bool Backend::persist(bool submit) {
    const QString path = QDir(m_directory).filePath("progress.json");
    m_progressError = path;
    QLockFile lock(path + ".lock");
    QJsonObject state;
    if (!QDir().mkpath(m_directory) || !lock.tryLock(0) || !readProgress(state))
        return false;

    const auto &lesson = m_course.lessons()[m_lesson];
    auto answers = state.value("answers").toObject();
    if (submit) {
        const auto &q = *currentQuestion();
        auto local = answers.value(lesson.id).toObject();
        // Another open window may already have passed this question.
        if (local.value(q.prompt).toString() != q.options[q.correct])
            local.insert(q.prompt, q.options[m_selected]);
        answers.insert(lesson.id, local);
    }
    QJsonArray done;
    for (const auto &entry : m_course.lessons())
        if (passed(entry, answers.value(entry.id).toObject()))
            done.append(entry.id);
    auto exercises = state.value("exercises").toObject();
    for (auto it = m_exerciseChanges.cbegin(); it != m_exerciseChanges.cend(); ++it) {
        const auto &[lessonIndex, pageIndex] = it.key();
        const auto &id = m_course.lessons()[lessonIndex].id;
        const QString page = QString::number(pageIndex);
        auto local = exercises.value(id).toObject();
        auto entry = local.value(page).toObject();
        for (auto field = it->begin(); field != it->end(); ++field) {
            if (field.value().isNull())
                entry.remove(field.key());
            else
                entry.insert(field.key(), field.value());
        }
        local.insert(page, entry);
        exercises.insert(id, local);
    }
    state = {{"version", 3}, {"lastLesson", lesson.id}, {"page", m_page},
             {"answers", answers}, {"completed", done}, {"exercises", exercises}};
    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    const QByteArray data = QJsonDocument(state).toJson();
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
        return false;
    m_progress = state;
    m_exerciseChanges.clear();
    m_progressError.clear();
    return true;
}

void Backend::runExample() {
    if (m_page >= readingPages() || m_runner.busy() || !m_runner.available())
        return;
    const auto &page = m_course.lessons()[m_lesson].pages[m_page];
    if (page.starter.isEmpty()) {
        m_runner.start(m_lesson, m_page, page.code, page.shouldFail);
    } else {
        const QString reader = exerciseCode();
        const QString source = reader + '\n' + page.check;
        saveExerciseChange(m_lesson, m_page, "attempted", true);
        m_runner.start(m_lesson, m_page, source, false, reader.count('\n') + 1);
    }
}
