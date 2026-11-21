#include "ParserPage.h"

#include "CodeEditor.h"
#include "MainController.h"
#include "SyntaxTreeView.h"
#include "Theme.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QVBoxLayout>

namespace {

const char *kHeaderStyle = "background-color: #1E1E22; border-bottom: 1px solid #2E2E32;";
const char *kHeaderTitleStyle = "color: #E5E2E1; font-weight: 600; font-size: 12px;";
const char *kUntitledLabel = "untitled_tokens.txt  •  Token List (tokenvalue , tokentype)";

QPushButton *makeSmallButton(const QString &text, const QString &tip, QWidget *parent) {
    auto *btn = new QPushButton(text, parent);
    btn->setToolTip(tip);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFixedHeight(26);
    btn->setStyleSheet("padding: 2px 10px; font-size: 12px;");
    return btn;
}

} // namespace

ParserPage::ParserPage(MainController *controller, QWidget *parent)
    : QWidget(parent), m_controller(controller) {
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setHandleWidth(5);
    splitter->addWidget(createInputPane());
    splitter->addWidget(createTreePane());
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes({460, 820});
    root->addWidget(splitter);

    setVerdict(Verdict::Idle, {});
}

// -----------------------------------------------------------------------------
//  UI construction
// -----------------------------------------------------------------------------

QWidget *ParserPage::createInputPane() {
    auto *pane = new QWidget(this);
    auto *layout = new QVBoxLayout(pane);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *header = new QWidget(pane);
    header->setFixedHeight(36);
    header->setStyleSheet(kHeaderStyle);
    auto *hl = new QHBoxLayout(header);
    hl->setContentsMargins(14, 0, 10, 0);
    hl->setSpacing(8);

    m_fileLabel = new QLabel(kUntitledLabel, header);
    m_fileLabel->setStyleSheet(kHeaderTitleStyle);
    hl->addWidget(m_fileLabel, 1);

    m_inputStatsLabel = new QLabel("0 lines", header);
    m_inputStatsLabel->setStyleSheet("color: #8A919D; font-family: 'JetBrains Mono', monospace; font-size: 11px;");
    hl->addWidget(m_inputStatsLabel);

    auto *openBtn = makeSmallButton("Open…", "Open a token-list file (Ctrl+Shift+O)", header);
    connect(openBtn, &QPushButton::clicked, this, &ParserPage::openTokenList);
    hl->addWidget(openBtn);

    auto *parseBtn = makeSmallButton("Parse  ▶", "Run the recursive-descent parser (F6)", header);
    parseBtn->setObjectName("primaryActionBtn");
    parseBtn->setStyleSheet("padding: 2px 14px; font-size: 12px;");
    connect(parseBtn, &QPushButton::clicked, this, &ParserPage::parse);
    hl->addWidget(parseBtn);

    layout->addWidget(header);

    m_input = new CodeEditor(pane);
    m_input->setPlaceholderText(
        "Enter one token per line as:   tokenvalue , tokentype\n\n"
        "Example:\n"
        "  read , READ\n"
        "  x , IDENTIFIER\n"
        "  ; , SEMICOLON\n"
        "  x , IDENTIFIER\n"
        "  := , ASSIGN\n"
        "  4 , NUMBER\n\n"
        "Or: open a token-list file, or scan code in the Scanner tab and use\n"
        "'Send to Parser'. Then press Parse (F6).");
    connect(m_input, &CodeEditor::statsChanged, this, &ParserPage::onEditorStatsChanged);
    layout->addWidget(m_input);

    return pane;
}

QWidget *ParserPage::createTreePane() {
    auto *pane = new QWidget(this);
    auto *layout = new QVBoxLayout(pane);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *header = new QWidget(pane);
    header->setFixedHeight(36);
    header->setStyleSheet(kHeaderStyle);
    auto *hl = new QHBoxLayout(header);
    hl->setContentsMargins(14, 0, 10, 0);
    hl->setSpacing(8);

    auto *title = new QLabel("Syntax Tree", header);
    title->setStyleSheet(kHeaderTitleStyle);
    hl->addWidget(title);

    m_verdictBadge = new QLabel(header);
    hl->addWidget(m_verdictBadge);
    hl->addStretch();

    m_zoomLabel = new QLabel("100%", header);
    m_zoomLabel->setStyleSheet("color: #8A919D; font-family: 'JetBrains Mono', monospace; font-size: 11px;");
    m_zoomLabel->setMinimumWidth(40);
    m_zoomLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    hl->addWidget(m_zoomLabel);

    auto *zoomOutBtn = makeSmallButton("−", "Zoom out (Ctrl + wheel)", header);
    auto *zoomInBtn = makeSmallButton("+", "Zoom in (Ctrl + wheel)", header);
    auto *fitBtn = makeSmallButton("Fit", "Fit the whole tree in the view", header);
    auto *exportBtn = makeSmallButton("Export Tree…", "Save the tree as indented text", header);
    auto *imageBtn = makeSmallButton("Save Image…", "Save the tree diagram as a PNG image", header);
    hl->addWidget(zoomOutBtn);
    hl->addWidget(zoomInBtn);
    hl->addWidget(fitBtn);
    hl->addWidget(exportBtn);
    hl->addWidget(imageBtn);
    layout->addWidget(header);

    m_treeView = new SyntaxTreeView(pane);
    layout->addWidget(m_treeView, 1);

    connect(zoomOutBtn, &QPushButton::clicked, m_treeView, &SyntaxTreeView::zoomOut);
    connect(zoomInBtn, &QPushButton::clicked, m_treeView, &SyntaxTreeView::zoomIn);
    connect(fitBtn, &QPushButton::clicked, m_treeView, &SyntaxTreeView::fitToView);
    connect(exportBtn, &QPushButton::clicked, this, &ParserPage::exportTree);
    connect(imageBtn, &QPushButton::clicked, this, &ParserPage::saveTreeImage);
    connect(m_treeView, &SyntaxTreeView::nodeActivated, this, &ParserPage::onNodeActivated);
    connect(m_treeView, &SyntaxTreeView::zoomChanged, this,
            [this](int percent) { m_zoomLabel->setText(QString("%1%").arg(percent)); });

    layout->addWidget(createVerdictRibbon());
    return pane;
}

QWidget *ParserPage::createVerdictRibbon() {
    m_ribbon = new QWidget(this);
    m_ribbon->setFixedHeight(46);
    auto *rl = new QHBoxLayout(m_ribbon);
    rl->setContentsMargins(14, 6, 14, 6);
    rl->setSpacing(10);

    m_ribbonIcon = new QLabel(m_ribbon);
    rl->addWidget(m_ribbonIcon);

    m_ribbonMessage = new QLabel(m_ribbon);
    m_ribbonMessage->setWordWrap(true);
    m_ribbonMessage->setTextInteractionFlags(Qt::TextSelectableByMouse);
    rl->addWidget(m_ribbonMessage, 1);

    m_goToLineBtn = new QPushButton("Go to line →", m_ribbon);
    m_goToLineBtn->setFixedHeight(28);
    m_goToLineBtn->setCursor(Qt::PointingHandCursor);
    m_goToLineBtn->setVisible(false);
    connect(m_goToLineBtn, &QPushButton::clicked, this, &ParserPage::onGoToErrorLine);
    rl->addWidget(m_goToLineBtn);

    return m_ribbon;
}

void ParserPage::setVerdict(Verdict verdict, const QString &message) {
    const QString badgeBase = "border-radius: 10px; padding: 2px 10px; font-size: 11px; font-weight: 700;";
    switch (verdict) {
        case Verdict::Idle:
            m_ribbon->setStyleSheet("background-color: #1A1A1D; border-top: 1px solid #2E2E32;");
            m_ribbonIcon->setText("ℹ");
            m_ribbonIcon->setStyleSheet("color: #8A919D; font-weight: bold; font-size: 14px;");
            m_ribbonMessage->setText(message.isEmpty()
                ? "Ready. Enter a token list (tokenvalue , tokentype) and press Parse (F6)."
                : message);
            m_ribbonMessage->setStyleSheet("color: #8A919D; font-size: 12px;");
            m_verdictBadge->setVisible(false);
            m_goToLineBtn->setVisible(false);
            break;

        case Verdict::Accepted:
            m_ribbon->setStyleSheet("background-color: #14241E; border-top: 1px solid #005144;");
            m_ribbonIcon->setText("✓");
            m_ribbonIcon->setStyleSheet("color: #61DAC1; font-weight: bold; font-size: 15px;");
            m_ribbonMessage->setText(message);
            m_ribbonMessage->setStyleSheet("color: #61DAC1; font-weight: 500; font-size: 12px;");
            m_verdictBadge->setText("ACCEPTED");
            m_verdictBadge->setStyleSheet("background-color: rgba(97, 218, 193, 0.15); color: #61DAC1; "
                                          "border: 1px solid rgba(97, 218, 193, 0.45); " + badgeBase);
            m_verdictBadge->setVisible(true);
            m_goToLineBtn->setVisible(false);
            break;

        case Verdict::Rejected:
            m_ribbon->setStyleSheet("background-color: #2D1416; border-top: 1px solid #93000A;");
            m_ribbonIcon->setText("✗");
            m_ribbonIcon->setStyleSheet("color: #FFB4AB; font-weight: bold; font-size: 15px;");
            m_ribbonMessage->setText(message);
            m_ribbonMessage->setStyleSheet("color: #FFB4AB; font-weight: 500; font-size: 12px;");
            m_verdictBadge->setText("NOT ACCEPTED");
            m_verdictBadge->setStyleSheet("background-color: rgba(255, 180, 171, 0.12); color: #FFB4AB; "
                                          "border: 1px solid rgba(255, 180, 171, 0.45); " + badgeBase);
            m_verdictBadge->setVisible(true);
            m_goToLineBtn->setText(QString("Go to line %1 →").arg(m_errorLine));
            m_goToLineBtn->setVisible(m_errorLine > 0);
            break;
    }
}

// -----------------------------------------------------------------------------
//  Actions
// -----------------------------------------------------------------------------

void ParserPage::setTokenListText(const QString &text, const QString &sourceLabel) {
    m_input->setPlainText(text);
    m_currentFilePath.clear();
    m_fileLabel->setText(sourceLabel);
}

void ParserPage::openTokenList() {
    const QString fileName = QFileDialog::getOpenFileName(
        this, "Open Token List",
        m_currentFilePath.isEmpty() ? QDir::currentPath() : QFileInfo(m_currentFilePath).absolutePath(),
        "Token Lists (*.txt *.tok *.tokens);;All Files (*.*)");

    if (fileName.isEmpty()) return;   // dialog cancelled: nothing to do

    QFileInfo info(fileName);
    if (!info.exists() || !info.isFile()) {
        QMessageBox::critical(this, "Open Token List", "The file does not exist:\n" + fileName);
        return;
    }

    QString content;
    QString error;
    if (!m_controller->loadFile(fileName, content, error)) {
        QMessageBox::critical(this, "Open Token List", "Failed to open file:\n" + error);
        return;
    }

    m_input->setPlainText(content);
    m_currentFilePath = fileName;
    m_fileLabel->setText(info.fileName() + "  •  " + fileName);

    m_tree.reset();
    m_errorLine = -1;
    m_input->clearErrorHighlight();
    m_treeView->showMessage("Token list loaded.\nPress Parse (F6) to build the syntax tree.");
    setVerdict(Verdict::Idle, QString("Loaded %1. Press Parse (F6).").arg(info.fileName()));
    emit statusMessage(QString("Token list loaded: %1").arg(info.fileName()));
    emit metricsChanged(0, 0, false);
}

void ParserPage::parse() {
    const QString text = m_input->toPlainText();
    m_input->clearErrorHighlight();

    if (text.trimmed().isEmpty()) {
        QMessageBox::information(this, "Parse",
            "The token list is empty.\n\nType or paste tokens as \"tokenvalue , tokentype\", "
            "open a token-list file, or send tokens from the Scanner tab.");
        return;
    }

    ParseOutcome outcome;
    double elapsedMs = 0.0;
    m_controller->parseTokenList(text, outcome, elapsedMs);

    m_tree = std::move(outcome.root);
    m_errorLine = outcome.errorLine;

    if (outcome.accepted) {
        m_treeView->setTree(m_tree.get());
        setVerdict(Verdict::Accepted,
                   QString("Accepted: the program is valid TINY. %1 statements, %2 tokens.")
                       .arg(outcome.statementCount).arg(outcome.tokenCount));
        emit statusMessage(QString("Parse completed: ACCEPTED (%1 ms)").arg(elapsedMs, 0, 'f', 2));
        emit metricsChanged(outcome.tokenCount, outcome.statementCount, false);
    } else {
        QString msg = QString("Not accepted. %1").arg(outcome.errorMessage);
        if (outcome.errorLine > 0) msg += QString("  [line %1]").arg(outcome.errorLine);
        if (outcome.extraErrorCount > 0) msg += QString("  (+%1 more bad lines)").arg(outcome.extraErrorCount);

        m_treeView->showMessage("No syntax tree: the input is not accepted.\nSee the message below.");
        setVerdict(Verdict::Rejected, msg);
        if (m_errorLine > 0) m_input->highlightErrorLine(m_errorLine, 1);
        emit statusMessage(QString("Parse completed: NOT ACCEPTED (%1 ms)").arg(elapsedMs, 0, 'f', 2));
        emit metricsChanged(outcome.tokenCount, 0, true);
    }
}

void ParserPage::exportTree() {
    if (!m_tree) {
        QMessageBox::information(this, "Export Syntax Tree",
                                 "There is no syntax tree to export. Parse an accepted token list first.");
        return;
    }

    QString defaultName = "syntax_tree.txt";
    if (!m_currentFilePath.isEmpty()) defaultName = QFileInfo(m_currentFilePath).baseName() + "_tree.txt";

    const QString path = QFileDialog::getSaveFileName(this, "Export Syntax Tree", defaultName,
                                                      "Text Files (*.txt);;All Files (*.*)");
    if (path.isEmpty()) return;

    QString error;
    if (m_controller->exportSyntaxTree(path, m_tree.get(), error)) {
        QMessageBox::information(this, "Export Successful", "Syntax tree exported to:\n" + path);
    } else {
        QMessageBox::critical(this, "Export Failed", "Failed to export the syntax tree:\n" + error);
    }
}

void ParserPage::saveTreeImage() {
    if (!m_treeView->hasTree()) {
        QMessageBox::information(this, "Save Tree Image",
                                 "There is no syntax tree to save. Parse an accepted token list first.");
        return;
    }

    QString defaultName = "syntax_tree.png";
    if (!m_currentFilePath.isEmpty()) defaultName = QFileInfo(m_currentFilePath).baseName() + "_tree.png";

    QString path = QFileDialog::getSaveFileName(this, "Save Tree Image", defaultName,
                                                "PNG Image (*.png);;JPEG Image (*.jpg)");
    if (path.isEmpty()) return;
    if (QFileInfo(path).suffix().isEmpty()) path += ".png";

    QString error;
    if (m_treeView->saveImage(path, error)) {
        QMessageBox::information(this, "Image Saved", "Syntax tree image saved to:\n" + path);
    } else {
        QMessageBox::critical(this, "Save Failed", "Failed to save the image:\n" + error);
    }
}

void ParserPage::clearAll() {
    m_input->clear();
    m_input->clearErrorHighlight();
    m_tree.reset();
    m_errorLine = -1;
    m_currentFilePath.clear();
    m_fileLabel->setText(kUntitledLabel);
    m_treeView->showMessage("No syntax tree yet.\nLoad or paste a token list, then press Parse (F6).");
    setVerdict(Verdict::Idle, {});
    emit statusMessage("Parser cleared. Ready.");
    emit metricsChanged(0, 0, false);
}

void ParserPage::onGoToErrorLine() {
    if (m_errorLine <= 0) return;
    m_input->highlightErrorLine(m_errorLine, 1);
    m_input->setFocus();
}

void ParserPage::onNodeActivated(int line) {
    if (line <= 0) return;
    m_input->highlightErrorLine(line, 1);
}

void ParserPage::onEditorStatsChanged(int lines, int /*chars*/) {
    m_inputStatsLabel->setText(QString("%1 lines").arg(lines));
}
