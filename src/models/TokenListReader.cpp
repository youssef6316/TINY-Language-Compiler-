#include "TokenListReader.h"

#include <sstream>

namespace {

std::string trim(const std::string& s) {
    const char* ws = " \t\r\n\f\v";
    size_t first = s.find_first_not_of(ws);
    if (first == std::string::npos) return {};
    size_t last = s.find_last_not_of(ws);
    return s.substr(first, last - first + 1);
}

} // namespace

TokenListReadResult readTokenList(const std::string& text) {
    TokenListReadResult result;
    std::istringstream in(text);
    std::string rawLine;
    int lineNo = 0;

    while (std::getline(in, rawLine)) {
        ++lineNo;
        const std::string line = trim(rawLine);
        if (line.empty()) continue;

        const size_t comma = line.rfind(',');
        if (comma == std::string::npos) {
            result.errors.push_back({lineNo,
                "Missing comma: expected \"tokenvalue , tokentype\" but got \"" + line + "\""});
            continue;
        }

        const std::string value = trim(line.substr(0, comma));
        const std::string typeName = trim(line.substr(comma + 1));

        if (value.empty()) {
            result.errors.push_back({lineNo, "Missing token value before the comma"});
            continue;
        }
        if (typeName.empty()) {
            result.errors.push_back({lineNo, "Missing token type after the comma"});
            continue;
        }

        TokenType type{};
        if (!tokenTypeFromString(typeName, type) || type == TokenType::ENDFILE) {
            result.errors.push_back({lineNo, "Unknown token type \"" + typeName + "\""});
            continue;
        }
        if (type == TokenType::UNKNOWN) {
            // Produced by the scanner for a lexical error (e.g. "@ , UNKNOWN").
            result.errors.push_back({lineNo,
                "Lexical error token \"" + value + "\" cannot be parsed (fix it in the source first)"});
            continue;
        }

        Token tok;
        tok.type = type;
        tok.value = value;
        tok.line = lineNo;
        tok.column = 1;
        result.tokens.push_back(std::move(tok));
    }

    return result;
}
