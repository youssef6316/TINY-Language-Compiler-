#pragma once

#include <QGraphicsView>
#include <QHash>
#include <QPoint>
#include <QRectF>
#include <QSizeF>
#include "SyntaxTree.h"

class QGraphicsScene;
class QGraphicsItem;

/**
 * @brief Zoomable canvas that draws a TINY syntax tree the way Louden's
 * Fig. 3.9 does:
 *  - statements are rectangles, expressions are ovals;
 *  - the statements of one sequence sit on the same row, joined left-to-right
 *    by horizontal sibling lines;
 *  - children hang one row below their parent, joined by lines from the
 *    parent's bottom edge.
 *
 * Interaction: Ctrl + mouse wheel zooms, dragging pans, clicking a node emits
 * nodeActivated(line) so the input editor can jump to the token that made it.
 */
class SyntaxTreeView : public QGraphicsView {
    Q_OBJECT

public:
    explicit SyntaxTreeView(QWidget *parent = nullptr);

    /// Rebuilds the drawing from `root` (the tree is only read, not kept).
    void setTree(const TreeNode *root);

    /// Removes the drawing and shows a centred hint message instead.
    void showMessage(const QString &message);

    bool hasTree() const { return m_hasTree; }

    /// Renders the whole tree into a PNG (or any Qt-supported image format).
    bool saveImage(const QString &filePath, QString &outError) const;

public slots:
    void zoomIn();
    void zoomOut();
    void fitToView();

signals:
    void nodeActivated(int line);
    void zoomChanged(int percent);

protected:
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    using RectMap = QHash<const TreeNode *, QRectF>;

    QSizeF nodeSize(const TreeNode *node) const;
    double layoutChain(const TreeNode *node, double x, int depth, RectMap &rects) const;
    void shiftChain(const TreeNode *node, double dx, RectMap &rects) const;
    void drawChain(const TreeNode *node, const RectMap &rects);
    QGraphicsItem *drawNode(const TreeNode *node, const QRectF &rect);

    void applyScale(double factor);

    QGraphicsScene *m_scene{nullptr};
    bool m_hasTree{false};
    bool m_autoFit{true};          // keep fitting on resize until the user zooms
    QPoint m_pressPos;
};
