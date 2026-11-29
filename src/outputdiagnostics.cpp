#include "outputdiagnostics.h"

#include <QHash>
#include <QRegularExpression>

namespace {

QString warningKind(const QString &message) {
    if (message.startsWith("unused variable:"))
        return "unusedVariable";
    if (message.startsWith("unused import"))
        return "unusedImport";
    if (message.contains(" is never used") || message.contains(" are never used")
        || message.contains(" is never read") || message.contains(" are never read")
        || message.contains(" is never constructed") || message.contains(" are never constructed"))
        return "deadCode";
    if (message == "variable does not need to be mutable")
        return "unusedMut";
    return "warning";
}

void addLocation(OutputDiagnostics &result, const QString &line, const QString &column, qsizetype readerLines) {
    if (readerLines >= 0 && line.toLongLong() > readerLines)
        result.guide.push_back({"hiddenLocation", {}});
    else
        result.guide.push_back({"location", {line, column}});
}

void analyzeCompiler(OutputDiagnostics &result, QStringView text, qsizetype readerLines) {
    static const QRegularExpression header(R"(^(warning|error)(?:\[(E\d{4})\])?: (.+)$)");
    static const QRegularExpression summary(R"(^\d+ warnings? emitted$)");
    static const QRegularExpression location(R"(^\s*--> (.+):(\d+):(\d+)$)");
    static const QRegularExpression variable(R"(^unused variable: `([^`]+)`)");
    static const QHash<QString, QString> codes{
        {"E0382", "moved"}, {"E0499", "mutableBorrow"}, {"E0502", "mixedBorrow"},
        {"E0308", "types"}, {"E0425", "missingName"}, {"E0384", "immutableAssignment"},
        {"E0597", "borrowedTooLong"},
    };

    qsizetype start = 0;
    for (const auto part : text.tokenize(u'\n')) {
        const QString line = (part.endsWith(u'\r') ? part.chopped(1) : part).toString();
        const auto match = header.match(line);
        if (match.hasMatch()) {
            const QString kind = match.captured(1);
            const QString message = match.captured(3);
            if (summary.match(message).hasMatch()) {
                result.blocks.push_back({"warningSummary", start});
            } else {
                result.blocks.push_back({kind, start});
                if (kind == "warning") {
                    const QString explanation = warningKind(message);
                    const auto name = variable.match(message);
                    result.guide.push_back({explanation, name.hasMatch() ? QStringList{name.captured(1)}
                                                                     : QStringList{message}});
                } else if (!message.startsWith("aborting due to ")) {
                    const QString code = match.captured(2);
                    const QString explanation = codes.value(code, code.isEmpty() ? "error" : "unknownError");
                    result.guide.push_back({explanation, explanation == "unknownError" ? QStringList{code} : QStringList{}});
                }
            }
        } else if (const auto position = location.match(line); position.hasMatch()) {
            if (position.captured(1) == "main.rs")
                addLocation(result, position.captured(2), position.captured(3), readerLines);
            else
                result.guide.push_back({"fileLocation", {position.captured(1), position.captured(2), position.captured(3)}});
        }
        start += part.size() + 1;
    }
}

void analyzeRuntime(OutputDiagnostics &result, QStringView text, qsizetype start, qsizetype readerLines, bool cargoTests = false) {
    static const QRegularExpression panicHeader(R"re(^thread '.*' (?:\(\d+\) )?panicked at (.+):(\d+):(\d+):\r?$)re",
                                                QRegularExpression::MultilineOption);
    static const QRegularExpression assertion(R"re(^assertion `left == right` failed[^\n]*\r?\n[ \t]*left: ([^\r\n]*)\r?\n[ \t]*right: ([^\r\n]*))re");
    static const QRegularExpression backtrace(R"((?:^|\n)(?:note: run with `RUST_BACKTRACE|stack backtrace:))");

    qsizetype previous = 0;
    for (auto headers = panicHeader.globalMatch(text.toString()); headers.hasNext();) {
        const auto header = headers.next();
        if (previous == 0 && !text.first(header.capturedStart()).trimmed().isEmpty())
            result.blocks.push_back({"normal", start});
        result.blocks.push_back({"panic", start + header.capturedStart()});
        previous = header.capturedEnd();
        QString message = text.sliced(previous, headers.hasNext() ? headers.peekNext().capturedStart() - previous
                                                                  : text.size() - previous).toString();
        if (cargoTests) {
            static const QRegularExpression footer(R"(\r?\n(?:---- |\r?\n(?:failures:|test result:)))");
            if (const auto match = footer.match(message); match.hasMatch()) {
                result.blocks.push_back({"normal", start + previous + message.indexOf('\n', match.capturedStart()) + 1});
                message.truncate(match.capturedStart());
            }
        }
        message = message.trimmed();
        if (const auto note = backtrace.match(message); note.hasMatch())
            message.truncate(note.capturedStart());

        if (message.startsWith("not yet implemented")) {
            result.guide.push_back({"todo", {}});
        } else if (const auto values = assertion.match(message); values.hasMatch()) {
            result.guide.push_back({"assertion", {values.captured(1), values.captured(2)}});
        } else {
            result.guide.push_back({"panic", {message.trimmed()}});
            if (header.captured(1) == "main.rs")
                addLocation(result, header.captured(2), header.captured(3), readerLines);
            else
                result.guide.push_back({"fileLocation", {header.captured(1), header.captured(2), header.captured(3)}});
        }
    }
    if (previous == 0 && !text.isEmpty())
        result.blocks.push_back({"normal", start});
}

} // namespace

OutputDiagnostics analyzeOutput(const QString &output, qsizetype compilerLength, const QString &status,
                                qsizetype readerLines) {
    OutputDiagnostics result;
    const QStringView text(output);
    analyzeCompiler(result, text.first(compilerLength), readerLines);
    analyzeRuntime(result, text.sliced(compilerLength), compilerLength, readerLines);
    if (status == "done")
        result.guide.push_back({readerLines >= 0 ? "passed" : "finished", {}});
    return result;
}

qsizetype cargoCompilerLength(const QString &output) {
    static const QRegularExpression running(R"(^[ \t]+(?:Running |Doc-tests ))",
                                            QRegularExpression::MultilineOption);
    const auto match = running.match(output);
    return match.hasMatch() ? match.capturedStart() : output.size();
}

bool cargoDownloadFailed(QStringView compiler) {
    static const QRegularExpression networkError(
        R"((?:failed to (?:download|fetch|update registry|clone into)|download of [^\n]+ failed|offline mode|Could not resolve host|Couldn.t resolve host|failed to connect))",
        QRegularExpression::CaseInsensitiveOption);
    return networkError.matchView(compiler).hasMatch();
}

bool cargoRejected(QStringView compiler) {
    static const QRegularExpression rustError(R"(^error(?:\[E\d{4}\]: |: [^\r\n]*\r?\n[ \t]+--> ))",
                                              QRegularExpression::MultilineOption);
    return compiler.contains(u"error: could not compile") && rustError.matchView(compiler).hasMatch();
}

OutputDiagnostics analyzeCargoOutput(const QString &output, const QString &status, bool check) {
    const auto split = cargoCompilerLength(output);
    if (!check)
        return analyzeOutput(output, split, status);
    OutputDiagnostics result;
    const QStringView text(output);
    analyzeCompiler(result, text.first(split), -1);
    analyzeRuntime(result, text.sliced(split), split, -1, true);

    static const QRegularExpression summary(R"(^test result: (?:ok|FAILED)\. (\d+) passed; (\d+) failed;)",
                                            QRegularExpression::MultilineOption);
    static const QRegularExpression failed(R"(^test (.+) \.\.\. FAILED\r?$)",
                                           QRegularExpression::MultilineOption);
    int passed = 0, failures = 0;
    auto summaries = summary.globalMatch(output, split);
    const bool hasSummary = summaries.hasNext();
    while (summaries.hasNext()) {
        const auto suite = summaries.next();
        passed += suite.captured(1).toInt();
        failures += suite.captured(2).toInt();
    }
    if (hasSummary)
        result.guide.push_front({"cargoTestCounts", {QString::number(passed), QString::number(failures)}});
    auto tests = failed.globalMatch(output, split);
    int index = hasSummary ? 1 : 0;
    while (tests.hasNext())
        result.guide.insert(index++, {"cargoTestFailed", {tests.next().captured(1)}});
    return result;
}
