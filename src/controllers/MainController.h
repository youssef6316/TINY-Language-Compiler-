#pragma once

#include <QString>
#include <memory>
#include <vector>
#include "Token.h"
#include "Scanner.h"
#include "SyntaxTree.h"

/**
 * @brief Everything the Parser view needs after one parse run.
 */
struct ParseOutcome {
    bool accepted{false};
    std::unique_ptr<TreeNode> root;   // set only when accepted
    int tokenCount{0};
    int statementCount{0};
    QString errorMessage;             // first reader/syntax error (empty when accepted)
    int errorLine{-1};                // token-list line of that error (-1 if none)
    int extraErrorCount{0};           // further bad lines found by the reader
};

/**
 * @brief Controller in the MVC pattern that coordinates between the models
 * (Scanner, TokenListReader, Parser) and the views (MainWindow, ParserPage).
 * Manages file I/O, scan/parse execution, and performance metrics.
 */
class MainController {
public:
    MainController() = default;

    /**
     * @brief Loads source code from a file into content string.
     */
    bool loadFile(const QString &filePath, QString &outContent, QString &outError);

    /**
     * @brief Exports tokens to a text file in accordance with project specifications:
     * Format: "<tokenvalue> , <tokentype>"
     */
    bool exportTokensToFile(const QString &filePath, const std::vector<Token> &tokens, QString &outError);

    /**
     * @brief Executes the lexical analysis on the given source code.
     * Computes tokens, counts errors, and measures elapsed time in milliseconds.
     */
    void scanSource(const QString &sourceCode,
                    std::vector<Token> &outTokens,
                    int &outErrorCount,
                    double &outElapsedMs);

    /**
     * @brief Reads a "tokenvalue , tokentype" list and parses it with the
     * recursive-descent parser. Reader errors and syntax errors both make the
     * outcome "not accepted" with a message and a token-list line.
     */
    void parseTokenList(const QString &tokenListText, ParseOutcome &outcome, double &outElapsedMs);

    /**
     * @brief Writes the syntax tree as indented text (Louden printTree style).
     */
    bool exportSyntaxTree(const QString &filePath, const TreeNode *root, QString &outError);
};

