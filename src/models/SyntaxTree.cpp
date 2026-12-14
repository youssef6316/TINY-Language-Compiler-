#include "SyntaxTree.h"

#include <sstream>

TreeNode::~TreeNode() {
    // Unlink the sibling chain one node at a time so that destroying a long
    // statement sequence does not recurse once per statement.
    std::unique_ptr<TreeNode> next = std::move(sibling);
    while (next) {
        next = std::move(next->sibling);
    }
}

std::unique_ptr<TreeNode> TreeNode::makeStmt(StmtKind k, int line) {
    auto node = std::make_unique<TreeNode>();
    node->kind = NodeKind::Stmt;
    node->stmt = k;
    node->line = line;
    return node;
}

std::unique_ptr<TreeNode> TreeNode::makeExp(ExpKind k, const std::string& attr, int line) {
    auto node = std::make_unique<TreeNode>();
    node->kind = NodeKind::Exp;
    node->exp = k;
    node->attr = attr;
    node->line = line;
    return node;
}

std::string nodeTitle(const TreeNode& node) {
    if (node.isStatement()) {
        switch (node.stmt) {
            case StmtKind::If:     return "if";
            case StmtKind::Repeat: return "repeat";
            case StmtKind::Assign: return "assign";
            case StmtKind::Read:   return "read";
            case StmtKind::Write:  return "write";
        }
    } else {
        switch (node.exp) {
            case ExpKind::Op:    return "op";
            case ExpKind::Const: return "const";
            case ExpKind::Id:    return "id";
        }
    }
    return "?";
}

std::string nodeAttrText(const TreeNode& node) {
    return node.attr.empty() ? std::string() : "(" + node.attr + ")";
}

int countStatements(const TreeNode* root) {
    int count = 0;
    for (const TreeNode* n = root; n; n = n->sibling.get()) {
        if (n->isStatement()) ++count;
        for (const auto& c : n->children) {
            count += countStatements(c.get());
        }
    }
    return count;
}

namespace {

void printNode(const TreeNode* root, int indent, std::ostringstream& out) {
    for (const TreeNode* n = root; n; n = n->sibling.get()) {
        out << std::string(static_cast<size_t>(indent), ' ');
        if (n->isStatement()) {
            switch (n->stmt) {
                case StmtKind::If:     out << "If"; break;
                case StmtKind::Repeat: out << "Repeat"; break;
                case StmtKind::Assign: out << "Assign to: " << n->attr; break;
                case StmtKind::Read:   out << "Read: " << n->attr; break;
                case StmtKind::Write:  out << "Write"; break;
            }
        } else {
            switch (n->exp) {
                case ExpKind::Op:    out << "Op: " << n->attr; break;
                case ExpKind::Const: out << "Const: " << n->attr; break;
                case ExpKind::Id:    out << "Id: " << n->attr; break;
            }
        }
        out << '\n';
        for (const auto& c : n->children) {
            printNode(c.get(), indent + 2, out);
        }
    }
}

} // namespace

std::string printTree(const TreeNode* root) {
    std::ostringstream out;
    printNode(root, 0, out);
    return out.str();
}
