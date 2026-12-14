#pragma once

#include "Token.h"
#include <string>
#include <vector>

/**
 * @brief A problem found while reading one line of a token list.
 */
struct ReaderError {
    int line{0};            // 1-based line number in the token-list text
    std::string message;
};

/**
 * @brief Result of reading a token list.
 * `tokens[i].line` is the line in the token-list text that produced the token,
 * so later syntax errors can point back at that line in the editor.
 */
struct TokenListReadResult {
    std::vector<Token> tokens;
    std::vector<ReaderError> errors;

    bool ok() const { return errors.empty(); }
};

/**
 * @brief Reads the parser's input format: one token per line, "tokenvalue , tokentype".
 *
 * Accepted spellings (all equivalent):
 *     x,IDENTIFIER      x, IDENTIFIER      x , IDENTIFIER
 *
 * Rules:
 *  - Each line is split on its LAST comma; value and type are trimmed.
 *  - Blank lines are skipped.
 *  - The type must be one of the course token types (case-insensitive),
 *    e.g. IF, THEN, ELSE, END, REPEAT, UNTIL, READ, WRITE, IDENTIFIER, NUMBER,
 *    ASSIGN, EQUAL, LESSTHAN, PLUS, MINUS, MULT, DIV, SEMICOLON,
 *    OPENBRACKET, CLOSEDBRACKET.
 *  - ENDFILE and UNKNOWN are not valid input types.
 *
 * Every bad line is reported (reading does not stop at the first one).
 */
TokenListReadResult readTokenList(const std::string& text);
