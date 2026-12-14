#pragma once

#include "SyntaxTree.h"
#include "Token.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief The first syntax error found by the parser.
 */
struct SyntaxError {
    std::string message;    // full human-readable message
    int tokenIndex{-1};     // index into the token vector (== size() when at end of input)
    int line{0};            // line of the offending token (token-list line for list input)
    std::string expected;   // what the grammar wanted, e.g. "THEN"
    std::string found;      // what was there, e.g. IDENTIFIER "x" / end of input
};

/**
 * @brief Outcome of Parser::parse().
 * accepted == true  -> root holds the syntax tree, error is empty.
 * accepted == false -> error describes the first syntax error, root is null.
 */
struct ParseResult {
    bool accepted{false};
    std::unique_ptr<TreeNode> root;
    std::optional<SyntaxError> error;
};

/**
 * @brief Recursive-descent parser for TINY.
 *
 * Grammar in EBNF (left recursion replaced by { } repetition, which makes it LL(1)):
 *
 *   program       -> stmt-sequence EOF
 *   stmt-sequence -> statement { ; statement }
 *   statement     -> if-stmt | repeat-stmt | assign-stmt | read-stmt | write-stmt
 *   if-stmt       -> if exp then stmt-sequence [ else stmt-sequence ] end
 *   repeat-stmt   -> repeat stmt-sequence until exp
 *   assign-stmt   -> identifier := exp
 *   read-stmt     -> read identifier
 *   write-stmt    -> write exp
 *   exp           -> simple-exp [ comparison-op simple-exp ]
 *   comparison-op -> < | =
 *   simple-exp    -> term { addop term }
 *   addop         -> + | -
 *   term          -> factor { mulop factor }
 *   mulop         -> * | /
 *   factor        -> ( exp ) | number | identifier
 *
 * How it works:
 *  - Every nonterminal above is one private member function that returns the
 *    subtree it recognised. The rules call each other recursively, so the C++
 *    call stack plays the role of the parse stack (no tables, no generator).
 *  - The decision at every choice point is made by looking at ONE token: the
 *    current token (m_tokens[m_pos]).
 *  - match(t) consumes the current token if it has type t, otherwise it raises
 *    a syntax error. Parsing stops at the first error.
 *  - The { } loops in simple-exp and term build LEFT-associative op nodes, and
 *    the nesting exp > simple-exp > term > factor gives * and / higher
 *    precedence than + and -, which are higher than < and =.
 */
class Parser {
public:
    explicit Parser(std::vector<Token> tokens);

    /// Parses the whole token vector. Never throws.
    ParseResult parse();

private:
    // ---- One function per grammar rule -------------------------------------
    std::unique_ptr<TreeNode> program();
    std::unique_ptr<TreeNode> stmtSequence();
    std::unique_ptr<TreeNode> statement();
    std::unique_ptr<TreeNode> ifStmt();
    std::unique_ptr<TreeNode> repeatStmt();
    std::unique_ptr<TreeNode> assignStmt();
    std::unique_ptr<TreeNode> readStmt();
    std::unique_ptr<TreeNode> writeStmt();
    std::unique_ptr<TreeNode> exp();
    std::unique_ptr<TreeNode> simpleExp();
    std::unique_ptr<TreeNode> term();
    std::unique_ptr<TreeNode> factor();

    // ---- Token helpers ------------------------------------------------------
    TokenType currentType() const;     // ENDFILE once all tokens are used
    const Token* current() const;      // nullptr at end of input
    int currentLine() const;           // line of current token (last line at end)

    /// Consumes the current token if it has the expected type, else raises an error.
    /// `expectedText` overrides the description used in the error message.
    Token match(TokenType expected, const std::string& expectedText = "");

    /// Builds and throws a SyntaxError ("expected <expected> but found <current>").
    [[noreturn]] void fail(const std::string& expected, const std::string& hint = "") const;

    std::string describeCurrent() const;

    std::vector<Token> m_tokens;
    size_t m_pos{0};
    int m_depth{0};                    // recursion guard for pathological nesting
};
