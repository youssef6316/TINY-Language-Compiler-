// Keep assert() active even in Release builds (CI runs the Release preset).
#undef NDEBUG

#include "Parser.h"
#include "Scanner.h"
#include "SyntaxTree.h"
#include "TokenListReader.h"

#include <cassert>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#ifndef TINY_ASSETS_DIR
#define TINY_ASSETS_DIR "assets"
#endif

namespace {

// The exact input given in the project description (section IV, Example).
const char* kSpecFactorialTokens =
    "read,READ\n"
    "x, IDENTIFIER\n"
    ";,SEMICOLON\n"
    "if,IF\n"
    "0,NUMBER\n"
    "<,LESSTHAN\n"
    "x,IDENTIFIER\n"
    "then,THEN\n"
    "fact, IDENTIFIER\n"
    ":=,ASSIGN\n"
    "1,NUMBER\n"
    ";,SEMICOLON\n"
    "repeat,REPEAT\n"
    "fact, IDENTIFIER\n"
    ":=,ASSIGN\n"
    "fact, IDENTIFIER\n"
    "*,MULT\n"
    "x, IDENTIFIER\n"
    ";,SEMICOLON\n"
    "x, IDENTIFIER\n"
    ":=,ASSIGN\n"
    "x, IDENTIFIER\n"
    "-,MINUS\n"
    "1,NUMBER\n"
    "until,UNTIL\n"
    "x, IDENTIFIER\n"
    "=,EQUAL\n"
    "0,NUMBER\n"
    ";,SEMICOLON\n"
    "write,WRITE\n"
    "fact, IDENTIFIER\n"
    "end,END\n";

// Fig. 3.9 of the spec, written in printTree() form.
const char* kFactorialTree =
    "Read: x\n"
    "If\n"
    "  Op: <\n"
    "    Const: 0\n"
    "    Id: x\n"
    "  Assign to: fact\n"
    "    Const: 1\n"
    "  Repeat\n"
    "    Assign to: fact\n"
    "      Op: *\n"
    "        Id: fact\n"
    "        Id: x\n"
    "    Assign to: x\n"
    "      Op: -\n"
    "        Id: x\n"
    "        Const: 1\n"
    "    Op: =\n"
    "      Id: x\n"
    "      Const: 0\n"
    "  Write\n"
    "    Id: fact\n";

/// Scans TINY source, converts it to the token-list text format, reads it back
/// and parses it: the same path the GUI's "Send to Parser" button takes.
ParseResult parseSource(const std::string& source) {
    Scanner scanner(source);
    std::string list;
    for (const auto& tok : scanner.tokenizeAll()) {
        list += tok.toExportString() + "\n";
    }
    auto read = readTokenList(list);
    assert(read.ok());
    return Parser(std::move(read.tokens)).parse();
}

ParseResult parseList(const std::string& list) {
    auto read = readTokenList(list);
    assert(read.ok());
    return Parser(std::move(read.tokens)).parse();
}

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    assert(in && "asset file not found");
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void expectRejected(const std::string& source, const std::string& messagePart, int line = -1) {
    ParseResult r = parseSource(source);
    if (r.accepted) {
        std::cerr << "Expected rejection but was accepted: " << source << "\n";
        assert(false);
    }
    assert(r.error.has_value());
    assert(!r.root);
    if (r.error->message.find(messagePart) == std::string::npos) {
        std::cerr << "Message mismatch for: " << source << "\n  got: " << r.error->message
                  << "\n  want substring: " << messagePart << "\n";
        assert(false);
    }
    if (line >= 0 && r.error->line != line) {
        std::cerr << "Line mismatch for: " << source << " got " << r.error->line
                  << " want " << line << "\n";
        assert(false);
    }
    std::cout << "    rejected as expected: " << r.error->message << "\n";
}

// ---------------------------------------------------------------------------
//  Token-list reader
// ---------------------------------------------------------------------------

void testReaderFormats() {
    auto r = readTokenList("x,IDENTIFIER\n  x , IDENTIFIER  \nx, identifier\r\n\n:= , ASSIGN\n");
    assert(r.ok());
    assert(r.tokens.size() == 4);
    for (int i = 0; i < 3; ++i) {
        assert(r.tokens[i].type == TokenType::IDENTIFIER);
        assert(r.tokens[i].value == "x");
    }
    assert(r.tokens[3].type == TokenType::ASSIGN && r.tokens[3].value == ":=");
    assert(r.tokens[3].line == 5);   // blank line 4 skipped, numbering kept
    std::cout << "[PASS] Reader accepts all spacing variants\n";
}

void testReaderErrors() {
    auto r = readTokenList("x IDENTIFIER\n,NUMBER\nfoo,BANANA\n@,UNKNOWN\ny,IDENTIFIER\n");
    assert(r.errors.size() == 4);
    assert(r.errors[0].line == 1 && r.errors[0].message.find("Missing comma") != std::string::npos);
    assert(r.errors[1].line == 2 && r.errors[1].message.find("Missing token value") != std::string::npos);
    assert(r.errors[2].line == 3 && r.errors[2].message.find("BANANA") != std::string::npos);
    assert(r.errors[3].line == 4 && r.errors[3].message.find("Lexical error") != std::string::npos);
    assert(r.tokens.size() == 1);
    std::cout << "[PASS] Reader reports bad lines with line numbers\n";
}

// ---------------------------------------------------------------------------
//  Accepted programs
// ---------------------------------------------------------------------------

void testSpecFactorialExample() {
    ParseResult r = parseList(kSpecFactorialTokens);
    assert(r.accepted);
    assert(!r.error.has_value());
    const std::string tree = printTree(r.root.get());
    if (tree != kFactorialTree) {
        std::cerr << "Tree mismatch. Got:\n" << tree;
        assert(false);
    }
    assert(countStatements(r.root.get()) == 7);
    std::cout << "[PASS] Spec example parses into the Fig. 3.9 tree\n";
}

void testPrecedence() {
    // a + b * c   ->   op(+)[ id(a), op(*)[ id(b), id(c) ] ]
    ParseResult r = parseSource("write a + b * c");
    assert(r.accepted);
    assert(printTree(r.root.get()) ==
           "Write\n"
           "  Op: +\n"
           "    Id: a\n"
           "    Op: *\n"
           "      Id: b\n"
           "      Id: c\n");

    // a * b < c + d   ->   comparison is the root
    r = parseSource("write a * b < c + d");
    assert(r.accepted);
    assert(r.root->child(0)->attr == "<");
    assert(r.root->child(0)->child(0)->attr == "*");
    assert(r.root->child(0)->child(1)->attr == "+");
    std::cout << "[PASS] Operator precedence\n";
}

void testLeftAssociativity() {
    // a - b - c   ->   (a - b) - c
    ParseResult r = parseSource("x := a - b - c");
    assert(r.accepted);
    assert(printTree(r.root.get()) ==
           "Assign to: x\n"
           "  Op: -\n"
           "    Op: -\n"
           "      Id: a\n"
           "      Id: b\n"
           "    Id: c\n");
    std::cout << "[PASS] Left associativity\n";
}

void testParentheses() {
    // (a + b) * c   ->   op(*)[ op(+)[a,b], c ]   (no node for the brackets)
    ParseResult r = parseSource("x := (a + b) * c");
    assert(r.accepted);
    assert(printTree(r.root.get()) ==
           "Assign to: x\n"
           "  Op: *\n"
           "    Op: +\n"
           "      Id: a\n"
           "      Id: b\n"
           "    Id: c\n");
    std::cout << "[PASS] Parentheses group without adding nodes\n";
}

void testIfElse() {
    ParseResult r = parseSource("if x < 0 then write 0 else write x; read y end");
    assert(r.accepted);
    const TreeNode* ifNode = r.root.get();
    assert(ifNode->isStatement() && ifNode->stmt == StmtKind::If);
    assert(ifNode->children.size() == 3);
    assert(ifNode->child(2)->stmt == StmtKind::Write);
    assert(ifNode->child(2)->sibling && ifNode->child(2)->sibling->stmt == StmtKind::Read);

    r = parseSource("if x = 1 then write 1 end");
    assert(r.accepted);
    assert(r.root->children.size() == 2);
    std::cout << "[PASS] if-then-end and if-then-else-end\n";
}

void testSampleFiles() {
    for (const char* name : {"sample1_factorial.tny", "sample3_fibonacci.tny"}) {
        ParseResult r = parseSource(readFile(std::string(TINY_ASSETS_DIR) + "/" + name));
        if (!r.accepted) {
            std::cerr << name << ": " << r.error->message << "\n";
            assert(false);
        }
    }
    // The bundled parser sample token lists.
    assert(parseList(readFile(std::string(TINY_ASSETS_DIR) + "/parser_factorial_tokens.txt")).accepted);
    assert(parseList(readFile(std::string(TINY_ASSETS_DIR) + "/parser_ifelse_tokens.txt")).accepted);
    {
        auto read = readTokenList(readFile(std::string(TINY_ASSETS_DIR) + "/parser_invalid_tokens.txt"));
        assert(read.ok());
        assert(!Parser(std::move(read.tokens)).parse().accepted);
    }
    std::cout << "[PASS] Sample programs and token lists\n";
}

// ---------------------------------------------------------------------------
//  Rejected programs
// ---------------------------------------------------------------------------

void testSyntaxErrors() {
    std::cout << "  Syntax error cases:\n";
    // Lines refer to the token list (one token per line): "write" is token #5.
    expectRejected("if x < 0\n write x end", "Expected THEN but found WRITE", 5);
    expectRejected("repeat x := x - 1 x = 0", "missing ';'");
    expectRejected("repeat x := x - 1", "Expected UNTIL but found end of input");
    expectRejected("x := ;", "Expected an expression");
    expectRejected("if x then write x; end", "no ';' before end");
    expectRejected("read x;", "no ';' before end");
    expectRejected("read x write x", "Expected SEMICOLON or end of input but found WRITE");
    expectRejected("x := (a + b", "Expected CLOSEDBRACKET but found end of input");
    expectRejected("read 5", "Expected IDENTIFIER but found NUMBER \"5\"");
    expectRejected("end", "Expected a statement");
    expectRejected("x = 1", "Expected ASSIGN but found EQUAL");
    expectRejected("if x then write x", "Expected ELSE or END but found end of input");
    std::cout << "[PASS] Syntax errors are reported with the right message and line\n";
}

void testEmptyInput() {
    ParseResult r = Parser(std::vector<Token>{}).parse();
    assert(!r.accepted);
    assert(r.error->message.find("Empty program") != std::string::npos);
    std::cout << "[PASS] Empty input is rejected\n";
}

void testUnknownTokenFromScanner() {
    // A scanner UNKNOWN token handed straight to the parser is a syntax error.
    Scanner scanner("x := 5 @ 3");
    ParseResult r = Parser(scanner.tokenizeAll()).parse();
    assert(!r.accepted);
    assert(r.error->found.find("UNKNOWN") != std::string::npos);
    std::cout << "[PASS] Lexical-error tokens are rejected by the parser\n";
}

void testDeepNesting() {
    std::string src = "x := " + std::string(5000, '(') + "1" + std::string(5000, ')');
    ParseResult r = parseSource(src);
    assert(!r.accepted);
    assert(r.error->message.find("too deep") != std::string::npos);

    std::string ok = "x := " + std::string(200, '(') + "1" + std::string(200, ')');
    assert(parseSource(ok).accepted);

    std::string longSeq = "read x";
    for (int i = 0; i < 20000; ++i) longSeq += "; x := x + 1";
    assert(parseSource(longSeq).accepted);
    std::cout << "[PASS] Deep nesting is refused cleanly; long sequences are fine\n";
}

} // namespace

int main() {
    std::cout << "=== Running TINY Parser Unit Tests ===\n";
    testReaderFormats();
    testReaderErrors();
    testSpecFactorialExample();
    testPrecedence();
    testLeftAssociativity();
    testParentheses();
    testIfElse();
    testSampleFiles();
    testSyntaxErrors();
    testEmptyInput();
    testUnknownTokenFromScanner();
    testDeepNesting();
    std::cout << "=== All Parser Tests Passed Successfully! ===\n";
    return 0;
}
