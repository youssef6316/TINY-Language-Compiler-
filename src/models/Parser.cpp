#include "Parser.h"

#include <utility>

namespace {

/// Thrown internally at the first syntax error; caught by Parser::parse().
struct SyntaxErrorException {
    SyntaxError error;
};

/// Maximum nesting of rule calls (deeply nested "((((...))))" or if/repeat).
constexpr int kMaxDepth = 2000;

/// RAII guard that counts recursion depth.
class DepthGuard {
public:
    explicit DepthGuard(int& depth) : m_depth(depth) { ++m_depth; }
    ~DepthGuard() { --m_depth; }
    DepthGuard(const DepthGuard&) = delete;
    DepthGuard& operator=(const DepthGuard&) = delete;
private:
    int& m_depth;
};

bool startsStatement(TokenType t) {
    return t == TokenType::IF || t == TokenType::REPEAT || t == TokenType::IDENTIFIER ||
           t == TokenType::READ || t == TokenType::WRITE;
}

const char* kMissingSemicolonHint = "missing ';' between two statements?";

} // namespace

Parser::Parser(std::vector<Token> tokens) : m_tokens(std::move(tokens)) {}

// =============================================================================
//  Entry point
// =============================================================================

ParseResult Parser::parse() {
    ParseResult result;
    m_pos = 0;
    m_depth = 0;

    if (m_tokens.empty()) {
        SyntaxError err;
        err.message = "Empty program: the token list contains no tokens";
        err.tokenIndex = 0;
        err.line = 1;
        err.expected = "a statement";
        err.found = "end of input";
        result.error = err;
        return result;
    }

    try {
        result.root = program();
        result.accepted = true;
    } catch (const SyntaxErrorException& ex) {
        result.root.reset();
        result.error = ex.error;
        result.accepted = false;
    }
    return result;
}

// =============================================================================
//  Grammar rules (one function per nonterminal)
// =============================================================================

// program -> stmt-sequence EOF
std::unique_ptr<TreeNode> Parser::program() {
    auto root = stmtSequence();
    if (currentType() != TokenType::ENDFILE) {
        // The only legal continuation after a complete statement is ';' or the end.
        fail("SEMICOLON or end of input",
             startsStatement(currentType()) ? kMissingSemicolonHint : "");
    }
    return root;
}

// stmt-sequence -> statement { ; statement }
// Statements are chained left to right through the `sibling` pointer.
std::unique_ptr<TreeNode> Parser::stmtSequence() {
    DepthGuard guard(m_depth);
    if (m_depth > kMaxDepth) {
        fail("less deeply nested statements", "nesting is too deep");
    }
    auto first = statement();
    TreeNode* last = first.get();

    while (currentType() == TokenType::SEMICOLON) {
        match(TokenType::SEMICOLON);
        last->sibling = statement();
        last = last->sibling.get();
    }
    return first;
}

// statement -> if-stmt | repeat-stmt | assign-stmt | read-stmt | write-stmt
// The current token alone selects the alternative (LL(1)).
std::unique_ptr<TreeNode> Parser::statement() {
    switch (currentType()) {
        case TokenType::IF:         return ifStmt();
        case TokenType::REPEAT:     return repeatStmt();
        case TokenType::IDENTIFIER: return assignStmt();
        case TokenType::READ:       return readStmt();
        case TokenType::WRITE:      return writeStmt();
        default: {
            const bool afterSemicolon =
                m_pos > 0 && m_tokens[m_pos - 1].type == TokenType::SEMICOLON;
            const TokenType t = currentType();
            const bool closesBlock = t == TokenType::END || t == TokenType::UNTIL ||
                                     t == TokenType::ELSE || t == TokenType::ENDFILE;
            fail("a statement (IF, REPEAT, IDENTIFIER, READ or WRITE)",
                 afterSemicolon && closesBlock
                     ? "';' separates statements in TINY, so there must be no ';' before end/until/else or at the end of the program"
                     : "");
        }
    }
}

// if-stmt -> if exp then stmt-sequence [ else stmt-sequence ] end
std::unique_ptr<TreeNode> Parser::ifStmt() {
    DepthGuard guard(m_depth);
    Token ifTok = match(TokenType::IF);
    auto node = TreeNode::makeStmt(StmtKind::If, ifTok.line);

    node->children.push_back(exp());                 // [0] test
    match(TokenType::THEN);
    node->children.push_back(stmtSequence());        // [1] then-part

    if (currentType() == TokenType::ELSE) {          // optional [ else ... ]
        match(TokenType::ELSE);
        node->children.push_back(stmtSequence());    // [2] else-part
        if (currentType() != TokenType::END) {
            fail("END", startsStatement(currentType()) ? kMissingSemicolonHint : "");
        }
    } else if (currentType() != TokenType::END) {
        fail("ELSE or END", startsStatement(currentType()) ? kMissingSemicolonHint : "");
    }
    match(TokenType::END);
    return node;
}

// repeat-stmt -> repeat stmt-sequence until exp
std::unique_ptr<TreeNode> Parser::repeatStmt() {
    DepthGuard guard(m_depth);
    Token repTok = match(TokenType::REPEAT);
    auto node = TreeNode::makeStmt(StmtKind::Repeat, repTok.line);

    node->children.push_back(stmtSequence());        // [0] body
    if (currentType() != TokenType::UNTIL) {
        fail("UNTIL", startsStatement(currentType()) ? kMissingSemicolonHint : "");
    }
    match(TokenType::UNTIL);
    node->children.push_back(exp());                 // [1] test
    return node;
}

// assign-stmt -> identifier := exp
std::unique_ptr<TreeNode> Parser::assignStmt() {
    Token id = match(TokenType::IDENTIFIER);
    auto node = TreeNode::makeStmt(StmtKind::Assign, id.line);
    node->attr = id.value;
    match(TokenType::ASSIGN);
    node->children.push_back(exp());                 // [0] value
    return node;
}

// read-stmt -> read identifier
std::unique_ptr<TreeNode> Parser::readStmt() {
    Token readTok = match(TokenType::READ);
    auto node = TreeNode::makeStmt(StmtKind::Read, readTok.line);
    node->attr = match(TokenType::IDENTIFIER).value;
    return node;
}

// write-stmt -> write exp
std::unique_ptr<TreeNode> Parser::writeStmt() {
    Token writeTok = match(TokenType::WRITE);
    auto node = TreeNode::makeStmt(StmtKind::Write, writeTok.line);
    node->children.push_back(exp());                 // [0] value
    return node;
}

// exp -> simple-exp [ comparison-op simple-exp ]      comparison-op -> < | =
std::unique_ptr<TreeNode> Parser::exp() {
    DepthGuard guard(m_depth);
    auto left = simpleExp();

    const TokenType t = currentType();
    if (t == TokenType::LESSTHAN || t == TokenType::EQUAL) {
        Token op = match(t);
        auto node = TreeNode::makeExp(ExpKind::Op, op.value, op.line);
        node->children.push_back(std::move(left));
        node->children.push_back(simpleExp());
        return node;
    }
    return left;
}

// simple-exp -> term { addop term }      addop -> + | -
// Each loop iteration makes the tree built so far the LEFT child of a new op
// node, so a - b - c becomes (a - b) - c (left associative).
std::unique_ptr<TreeNode> Parser::simpleExp() {
    auto left = term();
    while (currentType() == TokenType::PLUS || currentType() == TokenType::MINUS) {
        Token op = match(currentType());
        auto node = TreeNode::makeExp(ExpKind::Op, op.value, op.line);
        node->children.push_back(std::move(left));
        node->children.push_back(term());
        left = std::move(node);
    }
    return left;
}

// term -> factor { mulop factor }      mulop -> * | /
std::unique_ptr<TreeNode> Parser::term() {
    auto left = factor();
    while (currentType() == TokenType::MULT || currentType() == TokenType::DIV) {
        Token op = match(currentType());
        auto node = TreeNode::makeExp(ExpKind::Op, op.value, op.line);
        node->children.push_back(std::move(left));
        node->children.push_back(factor());
        left = std::move(node);
    }
    return left;
}

// factor -> ( exp ) | number | identifier
std::unique_ptr<TreeNode> Parser::factor() {
    DepthGuard guard(m_depth);
    if (m_depth > kMaxDepth) {
        fail("a shallower expression", "nesting is too deep");
    }

    switch (currentType()) {
        case TokenType::NUMBER: {
            Token num = match(TokenType::NUMBER);
            return TreeNode::makeExp(ExpKind::Const, num.value, num.line);
        }
        case TokenType::IDENTIFIER: {
            Token id = match(TokenType::IDENTIFIER);
            return TreeNode::makeExp(ExpKind::Id, id.value, id.line);
        }
        case TokenType::OPENBRACKET: {
            match(TokenType::OPENBRACKET);
            auto inner = exp();               // recursion: factor -> exp
            match(TokenType::CLOSEDBRACKET);
            return inner;                     // parentheses only group; no node
        }
        default:
            fail("an expression (NUMBER, IDENTIFIER or OPENBRACKET)");
    }
}

// =============================================================================
//  Token helpers
// =============================================================================

TokenType Parser::currentType() const {
    return m_pos < m_tokens.size() ? m_tokens[m_pos].type : TokenType::ENDFILE;
}

const Token* Parser::current() const {
    return m_pos < m_tokens.size() ? &m_tokens[m_pos] : nullptr;
}

int Parser::currentLine() const {
    if (m_pos < m_tokens.size()) return m_tokens[m_pos].line;
    return m_tokens.empty() ? 1 : m_tokens.back().line;
}

Token Parser::match(TokenType expected, const std::string& expectedText) {
    if (currentType() != expected) {
        fail(expectedText.empty() ? tokenTypeToString(expected) : expectedText);
    }
    return m_tokens[m_pos++];
}

std::string Parser::describeCurrent() const {
    const Token* tok = current();
    if (!tok) return "end of input";
    return tokenTypeToString(tok->type) + " \"" + tok->value + "\"";
}

void Parser::fail(const std::string& expected, const std::string& hint) const {
    SyntaxError err;
    err.expected = expected;
    err.found = describeCurrent();
    err.tokenIndex = static_cast<int>(m_pos);
    err.line = currentLine();
    err.message = "Expected " + expected + " but found " + err.found;
    if (!hint.empty()) {
        err.message += " (" + hint + ")";
    }
    throw SyntaxErrorException{err};
}
