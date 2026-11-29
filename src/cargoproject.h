#pragma once

#include <QList>
#include <QString>

struct ProjectFile {
    QString path;
    QString text;
};

using ProjectFiles = QList<ProjectFile>;

struct CargoProject {
    ProjectFiles files;
    ProjectFiles checks;
    ProjectFiles solution;
    bool opensWindow = false;

    bool isExercise() const { return !solution.isEmpty(); }
};

const ProjectFile *findProjectFile(const ProjectFiles &files, const QString &path);
bool validProjectPaths(const ProjectFiles &files);
bool parseProjectFiles(const QStringList &lines, ProjectFiles &files);
bool writeProject(const QString &directory, const ProjectFiles &files, QString &error);
