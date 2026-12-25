#include "cargoproject.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>

const ProjectFile *findProjectFile(const ProjectFiles &files, const QString &path) {
    for (const auto &file : files)
        if (file.path == path)
            return &file;
    return nullptr;
}

bool validProjectPaths(const ProjectFiles &files) {
    static const QRegularExpression pathPattern(R"(\A[A-Za-z0-9_][A-Za-z0-9_.-]*(?:/[A-Za-z0-9_][A-Za-z0-9_.-]*)*\z)");
    QSet<QString> names;
    for (const auto &file : files) {
        if (!pathPattern.match(file.path).hasMatch() || names.contains(file.path))
            return false;
        names.insert(file.path);
    }
    for (const auto &file : files)
        for (auto slash = file.path.indexOf('/'); slash >= 0; slash = file.path.indexOf('/', slash + 1))
            if (names.contains(file.path.left(slash)))
                return false;
    return true;
}

bool parseProjectFiles(const QStringList &lines, ProjectFiles &files) {
    for (const QString &line : lines) {
        if (line.startsWith("// file:")) {
            files.append({line.mid(8).trimmed(), {}});
        } else if (!files.isEmpty()) {
            files.last().text += line + '\n';
        } else if (!line.trimmed().isEmpty()) {
            return false;
        }
    }
    return !files.isEmpty() && validProjectPaths(files);
}

bool writeProject(const QString &directory, const ProjectFiles &files, QString &error) {
    if (!validProjectPaths(files) || !findProjectFile(files, "Cargo.toml")) {
        error = directory;
        return false;
    }
    const QDir root(directory);
    for (const auto &file : files) {
        const QString path = root.filePath(file.path);
        const QStringList components = file.path.split('/');
        QString parent = directory;
        for (const auto &component : components) {
            parent = QDir(parent).filePath(component);
            if (QFileInfo(parent).isSymLink()) {
                error = parent;
                return false;
            }
        }
        if (!QDir().mkpath(QFileInfo(path).path())) {
            error = path;
            return false;
        }

        // Written even when unchanged: projects share Cargo's target directory,
        // and Cargo compares modification times to see whether what it built
        // last, perhaps from another version, is still current.
        const QByteArray bytes = file.text.toUtf8();
        QSaveFile output(path);
        if (!output.open(QIODevice::WriteOnly) || output.write(bytes) != bytes.size() || !output.commit()) {
            error = output.errorString();
            return false;
        }
    }
    return true;
}
