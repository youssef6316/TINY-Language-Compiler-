#pragma once

#include <memory>
#include <string>
#include <vector>

/**
 * @brief Syntax tree for the TINY language, following Louden's representation
 * (Compiler Construction, Fig. 3.9 / Section 3.7).
 *
 *  - Statement nodes (drawn as rectangles): read, write, assign, if, repeat.
 *  - Expression nodes (drawn as ovals):     op, const, id.
 *  - A statement sequence is NOT a node: consecutive statements are linked
 *    left-to-right through the `sibling` pointer.
 *
 * Children layout per kind:
 *   If      children[0] = test exp, [1] = then-part, [2] = else-part (optional)
 *   Repeat  children[0] = body,     [1] = test exp
 *   Assign  children[0] = value exp           attr = variable name
 *   Read    (no children)                     attr = variable name
 *   Write   children[0] = exp
 *   Op      children[0] = left, [1] = right   attr = operator lexeme (+ - * / < =)
 *   Const   (leaf)                            attr = number lexeme
 *   Id      (leaf)                            attr = identifier name
 */

enum class NodeKind { Stmt, Exp };
enum class StmtKind { If, Repeat, Assign, Read, Write };
enum class ExpKind  { Op, Const, Id };

struct TreeNode {
    NodeKind kind{NodeKind::Stmt};
    StmtKind stmt{StmtKind::Read};
    ExpKind  exp{ExpKind::Id};

    std::string attr;     // name / number / operator lexeme (see table above)
    int line{0};          // line of the token that created the node (for highlighting)

    std::vector<std::unique_ptr<TreeNode>> children;
    std::unique_ptr<TreeNode> sibling;

    TreeNode() = default;
    TreeNode(const TreeNode&) = delete;
    TreeNode& operator=(const TreeNode&) = delete;

    /// Releases long sibling chains iteratively (avoids deep recursion on big programs).
    ~TreeNode();

    static std::unique_ptr<TreeNode> makeStmt(StmtKind k, int line);
    static std::unique_ptr<TreeNode> makeExp(ExpKind k, const std::string& attr, int line);

    bool isStatement() const { return kind == NodeKind::Stmt; }

    /// Child at index i, or nullptr when absent.
    const TreeNode* child(size_t i) const {
        return i < children.size() ? children[i].get() : nullptr;
    }
};

/// Short node title as drawn in Fig. 3.9: "read", "if", "assign", "op", "const", "id"...
std::string nodeTitle(const TreeNode& node);

/// Attribute line as drawn in Fig. 3.9: "(x)", "(<)", "(fact)"; empty for if/repeat/write.
std::string nodeAttrText(const TreeNode& node);

/// Number of statement nodes in the whole tree (siblings and nested).
int countStatements(const TreeNode* root);

/**
 * @brief Indented textual dump of the tree in Louden's printTree() style, e.g.
 * @code
 * Read: x
 * If
 *   Op: <
 *     Const: 0
 *     Id: x
 *   Assign to: fact
 *     Const: 1
 * @endcode
 * Used by the unit tests and by "Export Syntax Tree".
 */
std::string printTree(const TreeNode* root);
