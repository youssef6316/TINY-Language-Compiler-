#pragma once

#include <QString>
#include <QColor>
#include "Token.h"

/**
 * @brief Manages colors, typography, badges, and stylesheets
 * calibrated from the "TINY Lexical Analyzer Studio" design system.
 */
class Theme {
public:
    // Core Palette Colors - Disciplined 6-step graphite ramp
    static const QString COLOR_BACKGROUND;        // #121316: Base canvas / Editor / Tree view
    static const QString COLOR_SURFACE_LOW;       // #17181C: Panels, line gutter, table alt rows
    static const QString COLOR_SURFACE_CONTAINER; // #1D1F24: Headers, toolbars, inactive tabs
    static const QString COLOR_SURFACE_HIGH;      // #24262E: Buttons, cards, raised controls
    static const QString COLOR_SURFACE_HIGHEST;   // #2E313B: Hovered surfaces, active selections
    static const QString COLOR_BORDER;            // #282B33: Hairline subtle borders
    static const QString COLOR_BORDER_SUBTLE;     // #1F2128: Table gridlines and soft dividers
    static const QString COLOR_PRIMARY;           // #2563EB: Focused primary blue
    static const QString COLOR_PRIMARY_HOVER;     // #1D4ED8
    static const QString COLOR_PRIMARY_ACTIVE;    // #1E40AF
    static const QString COLOR_TEXT;              // #F1F2F6: High-contrast primary text
    static const QString COLOR_TEXT_SECONDARY;    // #9FA4B2: Labels, secondary headers
    static const QString COLOR_TEXT_MUTED;        // #646977: Placeholders, telemetry, hotkeys
    static const QString COLOR_ERROR;             // #F87171: Coral error indicator
    static const QString COLOR_ERROR_CONTAINER;   // #241517: Error ribbon background
    static const QString COLOR_SUCCESS;           // #34D399: Mint green verification

    // Token Category Colors (Calm semantic accents)
    static const QString COLOR_TOKEN_KEYWORD;     // #60A5FA: Steel blue
    static const QString COLOR_TOKEN_IDENTIFIER;  // #34D399: Mint teal
    static const QString COLOR_TOKEN_NUMBER;      // #FBBF24: Amber
    static const QString COLOR_TOKEN_OPERATOR;    // #F472B6: Rose operator
    static const QString COLOR_TOKEN_DELIMITER;   // #94A3B8: Slate delimiter
    static const QString COLOR_TOKEN_ERROR;       // #F87171: Coral red

    // Syntax Tree Colors (Parser tab)
    static const QString COLOR_NODE_STMT;         // #60A5FA: statement rectangles
    static const QString COLOR_NODE_OP;           // #FBBF24: op ovals
    static const QString COLOR_NODE_CONST;        // #C084FC: const ovals
    static const QString COLOR_NODE_ID;           // #34D399: id ovals
    static const QString COLOR_TREE_EDGE;         // #474C59: parent -> child lines
    static const QString COLOR_TREE_SIBLING_EDGE; // #3B82F6: statement -> next statement lines

    /**
     * @brief Generates the comprehensive application dark theme stylesheet.
     */
    static QString getApplicationStyleSheet();

    /**
     * @brief Generates the styled HTML chip/badge for a specific token type.
     */
    static QString getTokenBadgeHtml(TokenType type);

    /**
     * @brief Returns the text color for a token type.
     */
    static QColor getTokenColor(TokenType type);
};
