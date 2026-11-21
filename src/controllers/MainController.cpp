#include "MainController.h"
#include "Parser.h"
#include "TokenListReader.h"
#include <QFile>
#include <QTextStream>
#include <chrono>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif

bool MainController::loadFile(const QString &filePath, QString &outContent, QString &outError) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        outError = file.errorString();
        return false;
    }

    QTextStream in(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    in.setEncoding(QStringConverter::Utf8);
#else
    in.setCodec("UTF-8");
#endif
    outContent = in.readAll();
    file.close();
    return true;
}

bool MainController::exportTokensToFile(const QString &filePath, const std::vector<Token> &tokens, QString &outError) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        outError = file.errorString();
        return false;
    }

    QTextStream out(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    out.setEncoding(QStringConverter::Utf8);
#else
    out.setCodec("UTF-8");
#endif

    // Export each token in the exact specification format: "<tokenvalue> , <tokentype>"
    for (const auto &token : tokens) {
        out << QString::fromStdString(token.toExportString()) << "\n";
    }

    file.close();
    return true;
}

void MainController::scanSource(const QString &sourceCode,
                                std::vector<Token> &outTokens,
                                int &outErrorCount,
                                double &outElapsedMs) {
    auto start = std::chrono::high_resolution_clock::now();

    Scanner scanner(sourceCode.toStdString());
    outTokens = scanner.tokenizeAll(/*includeEndfile=*/false);
    outErrorCount = scanner.getErrorCount();

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsed = end - start;
    outElapsedMs = elapsed.count();
}


void MainController::parseTokenList(const QString &tokenListText, ParseOutcome &outcome, double &outElapsedMs) {
    auto start = std::chrono::high_resolution_clock::now();
    outcome = ParseOutcome{};

    TokenListReadResult read = readTokenList(tokenListText.toStdString());
    outcome.tokenCount = static_cast<int>(read.tokens.size());

    if (!read.ok()) {
        const ReaderError &first = read.errors.front();
        outcome.errorMessage = QString("Invalid token list: %1").arg(QString::fromStdString(first.message));
        outcome.errorLine = first.line;
        outcome.extraErrorCount = static_cast<int>(read.errors.size()) - 1;
    } else {
        Parser parser(std::move(read.tokens));
        ParseResult result = parser.parse();
        if (result.accepted) {
            outcome.accepted = true;
            outcome.statementCount = countStatements(result.root.get());
            outcome.root = std::move(result.root);
        } else {
            outcome.errorMessage = QString("Syntax error: %1").arg(QString::fromStdString(result.error->message));
            outcome.errorLine = result.error->line;
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    outElapsedMs = std::chrono::duration<double, std::milli>(end - start).count();
}

bool MainController::exportSyntaxTree(const QString &filePath, const TreeNode *root, QString &outError) {
    if (!root) {
        outError = "There is no syntax tree to export.";
        return false;
    }
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        outError = file.errorString();
        return false;
    }
    QTextStream out(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    out.setEncoding(QStringConverter::Utf8);
#else
    out.setCodec("UTF-8");
#endif
    out << "TINY syntax tree (accepted)\n";
    out << "Statements: " << countStatements(root) << "\n\n";
    out << QString::fromStdString(printTree(root));
    file.close();
    return true;
}
