#pragma once

#include <QStringList>

struct OutputGuideItem {
    QString kind;
    QStringList values;
};

struct OutputBlock {
    QString kind;
    qsizetype start;
};

struct OutputDiagnostics {
    QList<OutputGuideItem> guide;
    QList<OutputBlock> blocks;
};

// compilerLength splits rustc's output from the program's output. A reader line
// count of -1 means this is an example without a hidden check.
OutputDiagnostics analyzeOutput(const QString &output, qsizetype compilerLength, const QString &status,
                                qsizetype readerLines = -1);
