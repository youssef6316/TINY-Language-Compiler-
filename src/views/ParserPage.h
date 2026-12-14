#pragma once

#include <QWidget>
#include <memory>
#include "SyntaxTree.h"

class CodeEditor;
class SyntaxTreeView;
class MainController;
class QLabel;
class QPushButton;

/**
 * @brief The "Parser" tab.
 *
 * Left:  token-list input editor ("tokenvalue , tokentype" per line), typed,
 *        pasted, loaded from a file, or sent over from the Scanner tab.
 * Right: the syntax tree diagram, plus a verdict ribbon that says whether the
 *        program is accepted by the TINY grammar.
 */
class ParserPage : public QWidget {
    Q_OBJECT

public:
    explicit ParserPage(MainController *controller, QWidget *parent = nullptr);

    /// Replaces the input with `text` (e.g. tokens sent from the Scanner tab).
    void setTokenListText(const QString &text, const QString &sourceLabel);

    bool hasTree() const { return static_cast<bool>(m_tree); }

    /// The token-list editor (used by the Edit menu when this tab is active).
    CodeEditor *editor() const { return m_input; }

public slots:
    void openTokenList();
    void parse();
    void exportTree();
    void saveTreeImage();
    void clearAll();

signals:
    /// Short message for the main window's status bar.
    void statusMessage(const QString &message);
    /// Token/statement/error counts for the main window's status bar.
    void metricsChanged(int tokens, int statements, bool hasError);

private slots:
    void onGoToErrorLine();
    void onNodeActivated(int line);
    void onEditorStatsChanged(int lines, int chars);

private:
    QWidget *createInputPane();
    QWidget *createTreePane();
    QWidget *createVerdictRibbon();

    enum class Verdict { Idle, Accepted, Rejected };
    void setVerdict(Verdict verdict, const QString &message);

    MainController *m_controller;
    std::unique_ptr<TreeNode> m_tree;
    QString m_currentFilePath;
    int m_errorLine{-1};

    // Input pane
    CodeEditor *m_input{nullptr};
    QLabel *m_fileLabel{nullptr};
    QLabel *m_inputStatsLabel{nullptr};

    // Tree pane
    SyntaxTreeView *m_treeView{nullptr};
    QLabel *m_verdictBadge{nullptr};
    QLabel *m_zoomLabel{nullptr};

    // Verdict ribbon
    QWidget *m_ribbon{nullptr};
    QLabel *m_ribbonIcon{nullptr};
    QLabel *m_ribbonMessage{nullptr};
    QPushButton *m_goToLineBtn{nullptr};
};
