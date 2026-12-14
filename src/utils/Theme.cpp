#include "Theme.h"

// Core Palette Colors - Disciplined 6-step graphite ramp
const QString Theme::COLOR_BACKGROUND         = "#121316";
const QString Theme::COLOR_SURFACE_LOW        = "#17181C";
const QString Theme::COLOR_SURFACE_CONTAINER  = "#1D1F24";
const QString Theme::COLOR_SURFACE_HIGH       = "#24262E";
const QString Theme::COLOR_SURFACE_HIGHEST    = "#2E313B";
const QString Theme::COLOR_BORDER             = "#282B33";
const QString Theme::COLOR_BORDER_SUBTLE      = "#1F2128";
const QString Theme::COLOR_PRIMARY            = "#2563EB";
const QString Theme::COLOR_PRIMARY_HOVER      = "#1D4ED8";
const QString Theme::COLOR_PRIMARY_ACTIVE     = "#1E40AF";
const QString Theme::COLOR_TEXT               = "#F1F2F6";
const QString Theme::COLOR_TEXT_SECONDARY     = "#9FA4B2";
const QString Theme::COLOR_TEXT_MUTED         = "#646977";
const QString Theme::COLOR_ERROR              = "#F87171";
const QString Theme::COLOR_ERROR_CONTAINER    = "#241517";
const QString Theme::COLOR_SUCCESS            = "#34D399";

// Token Category Colors
const QString Theme::COLOR_TOKEN_KEYWORD      = "#60A5FA";
const QString Theme::COLOR_TOKEN_IDENTIFIER   = "#34D399";
const QString Theme::COLOR_TOKEN_NUMBER       = "#FBBF24";
const QString Theme::COLOR_TOKEN_OPERATOR     = "#F472B6";
const QString Theme::COLOR_TOKEN_DELIMITER    = "#94A3B8";
const QString Theme::COLOR_TOKEN_ERROR        = "#F87171";

// Syntax Tree Colors
const QString Theme::COLOR_NODE_STMT          = "#60A5FA";
const QString Theme::COLOR_NODE_OP            = "#FBBF24";
const QString Theme::COLOR_NODE_CONST         = "#C084FC";
const QString Theme::COLOR_NODE_ID            = "#34D399";
const QString Theme::COLOR_TREE_EDGE          = "#474C59";
const QString Theme::COLOR_TREE_SIBLING_EDGE  = "#3B82F6";

QString Theme::getApplicationStyleSheet() {
    return QString(R"(
        QWidget {
            background-color: %1;
            color: %2;
            font-family: "Inter", "Segoe UI", -apple-system, BlinkMacSystemFont, sans-serif;
            font-size: 13px;
        }

        QMainWindow {
            background-color: %1;
        }

        /* Menu Bar */
        QMenuBar {
            background-color: %3;
            color: %4;
            border-bottom: 1px solid %5;
            padding: 3px 8px;
            font-size: 12px;
            font-weight: 500;
        }
        QMenuBar::item {
            background: transparent;
            padding: 4px 10px;
            border-radius: 4px;
            margin-right: 2px;
        }
        QMenuBar::item:selected {
            background-color: %6;
            color: #FFFFFF;
        }

        QMenu {
            background-color: %7;
            color: %2;
            border: 1px solid %5;
            border-radius: 6px;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 24px 6px 16px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background-color: %8;
            color: #FFFFFF;
        }
        QMenu::separator {
            height: 1px;
            background: %5;
            margin: 4px 6px;
        }

        /* Toolbar */
        QToolBar {
            background-color: %3;
            border-bottom: 1px solid %5;
            padding: 6px 16px;
            spacing: 8px;
        }

        /* Standard Push Button */
        QPushButton {
            background-color: %6;
            color: %4;
            border: 1px solid #32353F;
            border-radius: 5px;
            padding: 5px 14px;
            font-weight: 500;
            font-size: 12px;
        }
        QPushButton:hover {
            background-color: %9;
            border-color: #3E424E;
            color: #FFFFFF;
        }
        QPushButton:pressed {
            background-color: %7;
        }

        /* Primary Hero Action Button */
        QPushButton#primaryActionBtn {
            background-color: %8;
            color: #FFFFFF;
            border: 1px solid #1D4ED8;
            border-radius: 5px;
            padding: 5px 16px;
            font-weight: 600;
            font-size: 12px;
        }
        QPushButton#primaryActionBtn:hover {
            background-color: %10;
            border-color: %11;
        }
        QPushButton#primaryActionBtn:pressed {
            background-color: %11;
        }

        /* Destructive / Clear Button */
        QPushButton#clearActionBtn {
            background-color: #23191B;
            color: #E08585;
            border: 1px solid #3D2124;
            border-radius: 5px;
            padding: 5px 14px;
            font-weight: 500;
            font-size: 12px;
        }
        QPushButton#clearActionBtn:hover {
            background-color: #7F1D1D;
            border-color: #991B1B;
            color: #FFFFFF;
            font-weight: 600;
        }
        QPushButton#clearActionBtn:pressed {
            background-color: #5B1414;
        }

        /* Quiet Toolbar Action Button (e.g., Export Tokens) */
        QPushButton#exportActionBtn {
            background-color: %6;
            color: %4;
            border: 1px solid #32353F;
            border-radius: 5px;
            padding: 5px 14px;
            font-weight: 500;
            font-size: 12px;
        }
        QPushButton#exportActionBtn:hover {
            background-color: %9;
            border-color: #3E424E;
            color: #FFFFFF;
        }
        QPushButton#exportActionBtn:pressed {
            background-color: %7;
        }

        /* Search Filter Input */
        QLineEdit {
            background-color: %7;
            border: 1px solid %5;
            border-radius: 5px;
            padding: 4px 10px;
            color: %2;
            font-family: "JetBrains Mono", "Consolas", monospace;
            font-size: 12px;
        }
        QLineEdit:focus {
            border: 1px solid %8;
            background-color: %3;
        }

        /* Splitter */
        QSplitter::handle {
            background-color: %5;
        }
        QSplitter::handle:hover {
            background-color: %8;
        }

        /* Table Widget */
        QTableWidget {
            background-color: %1;
            alternate-background-color: %3;
            border: none;
            gridline-color: %12;
            color: %2;
            selection-background-color: #1E3A5F;
            selection-color: #FFFFFF;
            font-family: "JetBrains Mono", "Consolas", monospace;
            font-size: 12px;
        }
        QTableWidget::item {
            padding: 4px 10px;
        }

        QHeaderView::section {
            background-color: %7;
            color: %4;
            padding: 6px 12px;
            border: none;
            border-right: 1px solid %5;
            border-bottom: 1px solid %5;
            font-size: 11px;
            font-weight: 500;
            text-transform: none;
        }

        /* Scrollbars */
        QScrollBar:vertical {
            background: %1;
            width: 8px;
            margin: 0px;
        }
        QScrollBar::handle:vertical {
            background: %6;
            min-height: 24px;
            border-radius: 4px;
        }
        QScrollBar::handle:vertical:hover {
            background: %9;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QScrollBar:horizontal {
            background: %1;
            height: 8px;
            margin: 0px;
        }
        QScrollBar::handle:horizontal {
            background: %6;
            min-width: 24px;
            border-radius: 4px;
        }
        QScrollBar::handle:horizontal:hover {
            background: %9;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0px;
        }

        /* Status Bar */
        QStatusBar {
            background-color: %3;
            color: %13;
            border-top: 1px solid %5;
            font-family: "JetBrains Mono", "Consolas", monospace;
            font-size: 11px;
            font-weight: 400;
            padding: 2px 12px;
        }
        QStatusBar QLabel {
            background: transparent;
            color: %4;
            padding: 2px 6px;
        }

        /* Scanner / Parser tabs */
        QTabWidget::pane {
            border: none;
            border-top: 1px solid %5;
        }
        QTabBar {
            background-color: %3;
        }
        QTabBar::tab {
            background-color: %3;
            color: %4;
            padding: 8px 22px;
            border: none;
            border-bottom: 2px solid transparent;
            font-size: 12px;
            font-weight: 500;
        }
        QTabBar::tab:hover {
            color: %2;
            background-color: %7;
        }
        QTabBar::tab:selected {
            color: #FFFFFF;
            background-color: %1;
            border-bottom: 2px solid %8;
            font-weight: 600;
        }

        /* Syntax tree canvas */
        QGraphicsView {
            border: none;
            background-color: %1;
        }

        /* Tooltip */
        QToolTip {
            background-color: %7;
            color: %2;
            border: 1px solid %5;
            border-radius: 4px;
            padding: 5px 9px;
            font-size: 12px;
        }
    )")
    .arg(COLOR_BACKGROUND)         // %1
    .arg(COLOR_TEXT)               // %2
    .arg(COLOR_SURFACE_LOW)        // %3
    .arg(COLOR_TEXT_SECONDARY)     // %4
    .arg(COLOR_BORDER)             // %5
    .arg(COLOR_SURFACE_HIGH)       // %6
    .arg(COLOR_SURFACE_CONTAINER)  // %7
    .arg(COLOR_PRIMARY)            // %8
    .arg(COLOR_SURFACE_HIGHEST)    // %9
    .arg(COLOR_PRIMARY_HOVER)      // %10
    .arg(COLOR_PRIMARY_ACTIVE)     // %11
    .arg(COLOR_BORDER_SUBTLE)      // %12
    .arg(COLOR_TEXT_MUTED);        // %13
}

QString Theme::getTokenBadgeHtml(TokenType type) {
    QString bg;
    QString fg;
    QString border;
    QString label = QString::fromStdString(tokenTypeToString(type));

    switch (type) {
        case TokenType::IF:
        case TokenType::THEN:
        case TokenType::ELSE:
        case TokenType::END:
        case TokenType::REPEAT:
        case TokenType::UNTIL:
        case TokenType::READ:
        case TokenType::WRITE:
            bg = "rgba(96, 165, 250, 0.12)";
            fg = COLOR_TOKEN_KEYWORD;
            border = "rgba(96, 165, 250, 0.28)";
            break;

        case TokenType::IDENTIFIER:
            bg = "rgba(52, 211, 153, 0.12)";
            fg = COLOR_TOKEN_IDENTIFIER;
            border = "rgba(52, 211, 153, 0.28)";
            break;

        case TokenType::NUMBER:
            bg = "rgba(251, 191, 36, 0.12)";
            fg = COLOR_TOKEN_NUMBER;
            border = "rgba(251, 191, 36, 0.28)";
            break;

        case TokenType::ASSIGN:
        case TokenType::LESSTHAN:
        case TokenType::EQUAL:
        case TokenType::PLUS:
        case TokenType::MINUS:
        case TokenType::MULT:
        case TokenType::DIV:
            bg = "rgba(244, 114, 182, 0.12)";
            fg = COLOR_TOKEN_OPERATOR;
            border = "rgba(244, 114, 182, 0.28)";
            break;

        case TokenType::SEMICOLON:
        case TokenType::OPENBRACKET:
        case TokenType::CLOSEDBRACKET:
            bg = "rgba(148, 163, 184, 0.10)";
            fg = COLOR_TOKEN_DELIMITER;
            border = "rgba(148, 163, 184, 0.22)";
            break;

        case TokenType::UNKNOWN:
        default:
            bg = "rgba(248, 113, 113, 0.14)";
            fg = COLOR_TOKEN_ERROR;
            border = "rgba(248, 113, 113, 0.35)";
            break;
    }

    return QString("<span style=\"background-color:%1; color:%2; border:1px solid %3; "
                   "border-radius:4px; padding:2px 7px; font-weight:500; font-size:11px; "
                   "font-family:'JetBrains Mono','Consolas',monospace;\">%4</span>")
           .arg(bg, fg, border, label);
}

QColor Theme::getTokenColor(TokenType type) {
    switch (type) {
        case TokenType::IF:
        case TokenType::THEN:
        case TokenType::ELSE:
        case TokenType::END:
        case TokenType::REPEAT:
        case TokenType::UNTIL:
        case TokenType::READ:
        case TokenType::WRITE:
            return QColor(COLOR_TOKEN_KEYWORD);
        case TokenType::IDENTIFIER:
            return QColor(COLOR_TOKEN_IDENTIFIER);
        case TokenType::NUMBER:
            return QColor(COLOR_TOKEN_NUMBER);
        case TokenType::ASSIGN:
        case TokenType::LESSTHAN:
        case TokenType::EQUAL:
        case TokenType::PLUS:
        case TokenType::MINUS:
        case TokenType::MULT:
        case TokenType::DIV:
            return QColor(COLOR_TOKEN_OPERATOR);
        case TokenType::SEMICOLON:
        case TokenType::OPENBRACKET:
        case TokenType::CLOSEDBRACKET:
            return QColor(COLOR_TOKEN_DELIMITER);
        case TokenType::UNKNOWN:
        default:
            return QColor(COLOR_TOKEN_ERROR);
    }
}
