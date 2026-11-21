#include "SyntaxTreeView.h"
#include "Theme.h"

#include <QFontMetricsF>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsPathItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QImage>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QWheelEvent>
#include <QtMath>

#include <algorithm>

namespace {

// Geometry (scene units = pixels at 100% zoom)
constexpr double kNodeHeight   = 46.0;
constexpr double kRowGap       = 54.0;   // vertical space between rows
constexpr double kSiblingGap   = 34.0;   // horizontal gap between statements in a sequence
constexpr double kChildGap     = 22.0;   // horizontal gap between child subtrees
constexpr double kMinNodeWidth = 70.0;
constexpr double kPaddingX     = 16.0;
constexpr double kMaxScale     = 4.0;
constexpr double kMinScale     = 0.05;
constexpr double kMaxFitScale  = 1.25;   // never blow small trees up beyond this

constexpr int kLineRole = 0;             // QGraphicsItem::data() key holding the token line

QFont titleFont() {
    QFont f("Inter");
    f.setStyleHint(QFont::SansSerif);
    f.setPixelSize(13);
    f.setBold(true);
    return f;
}

QFont attrFont() {
    QFont f("JetBrains Mono");
    f.setStyleHint(QFont::Monospace);
    f.setPixelSize(12);
    return f;
}

QColor accentFor(const TreeNode *node) {
    if (node->isStatement()) return QColor(Theme::COLOR_NODE_STMT);
    switch (node->exp) {
        case ExpKind::Op:    return QColor(Theme::COLOR_NODE_OP);
        case ExpKind::Const: return QColor(Theme::COLOR_NODE_CONST);
        case ExpKind::Id:    return QColor(Theme::COLOR_NODE_ID);
    }
    return QColor(Theme::COLOR_TEXT);
}

double rowY(int depth) { return depth * (kNodeHeight + kRowGap); }

QPoint eventPos(const QMouseEvent *event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return event->position().toPoint();
#else
    return event->pos();
#endif
}

} // namespace

SyntaxTreeView::SyntaxTreeView(QWidget *parent) : QGraphicsView(parent) {
    m_scene = new QGraphicsScene(this);
    setScene(m_scene);
    setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setBackgroundBrush(QColor(Theme::COLOR_BACKGROUND));
    setFrameShape(QFrame::NoFrame);
    showMessage("No syntax tree yet.\nLoad or paste a token list, then press Parse (F6).");
}

// -----------------------------------------------------------------------------
//  Public API
// -----------------------------------------------------------------------------

void SyntaxTreeView::setTree(const TreeNode *root) {
    m_scene->clear();
    m_hasTree = false;
    if (!root) {
        showMessage("Empty tree.");
        return;
    }

    RectMap rects;
    layoutChain(root, 0.0, 0, rects);
    drawChain(root, rects);
    m_hasTree = true;

    m_scene->setSceneRect(m_scene->itemsBoundingRect().adjusted(-40, -40, 40, 40));
    m_autoFit = true;
    fitToView();
}

void SyntaxTreeView::showMessage(const QString &message) {
    m_scene->clear();
    m_hasTree = false;
    auto *text = m_scene->addSimpleText(message, titleFont());
    text->setBrush(QColor(Theme::COLOR_TEXT_MUTED));
    const QRectF r = text->boundingRect();
    text->setPos(-r.width() / 2, -r.height() / 2);
    m_scene->setSceneRect(text->sceneBoundingRect().adjusted(-200, -150, 200, 150));
    resetTransform();
    centerOn(0, 0);
    emit zoomChanged(100);
}

bool SyntaxTreeView::saveImage(const QString &filePath, QString &outError) const {
    if (!m_hasTree) {
        outError = "There is no syntax tree to save. Parse a token list first.";
        return false;
    }
    const QRectF source = m_scene->itemsBoundingRect().adjusted(-30, -30, 30, 30);

    // Render at 2x for crisp output, but stay within sane image dimensions.
    double scale = 2.0;
    const double maxSide = 16000.0;
    scale = std::min(scale, maxSide / std::max(source.width(), source.height()));
    const QSize size(qCeil(source.width() * scale), qCeil(source.height() * scale));

    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    if (image.isNull()) {
        outError = "The tree is too large to render as an image.";
        return false;
    }
    image.fill(QColor(Theme::COLOR_BACKGROUND));
    {
        QPainter painter(&image);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        m_scene->render(&painter, QRectF(QPointF(0, 0), QSizeF(size)), source);
    }
    if (!image.save(filePath)) {
        outError = "Could not write the image file (check the folder and file extension).";
        return false;
    }
    return true;
}

// -----------------------------------------------------------------------------
//  Zoom
// -----------------------------------------------------------------------------

void SyntaxTreeView::zoomIn()  { m_autoFit = false; applyScale(1.2); }
void SyntaxTreeView::zoomOut() { m_autoFit = false; applyScale(1.0 / 1.2); }

void SyntaxTreeView::fitToView() {
    if (!m_hasTree) return;
    const QRectF bounds = m_scene->itemsBoundingRect().adjusted(-24, -24, 24, 24);
    fitInView(bounds, Qt::KeepAspectRatio);
    if (transform().m11() > kMaxFitScale) {
        setTransform(QTransform::fromScale(kMaxFitScale, kMaxFitScale));
        centerOn(bounds.center());
    }
    emit zoomChanged(qRound(transform().m11() * 100));
}

void SyntaxTreeView::applyScale(double factor) {
    const double current = transform().m11();
    const double target = std::clamp(current * factor, kMinScale, kMaxScale);
    scale(target / current, target / current);
    emit zoomChanged(qRound(transform().m11() * 100));
}

void SyntaxTreeView::wheelEvent(QWheelEvent *event) {
    if (event->modifiers() & Qt::ControlModifier) {
        m_autoFit = false;
        applyScale(event->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15);
        event->accept();
        return;
    }
    QGraphicsView::wheelEvent(event);
}

void SyntaxTreeView::resizeEvent(QResizeEvent *event) {
    QGraphicsView::resizeEvent(event);
    if (m_hasTree && m_autoFit) fitToView();
}

// -----------------------------------------------------------------------------
//  Click-to-locate (a click is a press + release without dragging)
// -----------------------------------------------------------------------------

void SyntaxTreeView::mousePressEvent(QMouseEvent *event) {
    m_pressPos = eventPos(event);
    QGraphicsView::mousePressEvent(event);
}

void SyntaxTreeView::mouseReleaseEvent(QMouseEvent *event) {
    QGraphicsView::mouseReleaseEvent(event);
    if (event->button() != Qt::LeftButton) return;
    const QPoint pos = eventPos(event);
    if ((pos - m_pressPos).manhattanLength() > 4) return;   // it was a drag

    for (QGraphicsItem *item = itemAt(pos); item; item = item->parentItem()) {
        const QVariant line = item->data(kLineRole);
        if (line.isValid()) {
            emit nodeActivated(line.toInt());
            return;
        }
    }
}

// -----------------------------------------------------------------------------
//  Layout
//
//  layoutChain() places a whole sibling chain (a statement sequence, or a single
//  expression) starting at x on row `depth`, and returns the right edge of
//  everything it placed. For each node of the chain:
//    1. its children's chains are laid out side by side on the next row;
//    2. the node is centred above the FIRST node of each child chain (as in
//       Fig. 3.9, where `if` sits above its test and the start of its then-part);
//    3. if the node is wider than that allows, the children are pushed right;
//    4. the next sibling starts to the right of this node's entire subtree.
//  Because every subtree owns its own horizontal band, nothing can overlap.
// -----------------------------------------------------------------------------

QSizeF SyntaxTreeView::nodeSize(const TreeNode *node) const {
    const QFontMetricsF titleFm(titleFont());
    const QFontMetricsF attrFm(attrFont());
    const QString title = QString::fromStdString(nodeTitle(*node));
    const QString attr = QString::fromStdString(nodeAttrText(*node));
    double textW = std::max(titleFm.horizontalAdvance(title), attrFm.horizontalAdvance(attr));
    double w = std::max(kMinNodeWidth, textW + 2 * kPaddingX);
    if (!node->isStatement()) w *= 1.25;   // ovals need extra room for the same text
    return {w, kNodeHeight};
}

double SyntaxTreeView::layoutChain(const TreeNode *node, double x, int depth, RectMap &rects) const {
    double cursor = x;
    bool first = true;

    for (const TreeNode *n = node; n; n = n->sibling.get()) {
        if (!first) cursor += kSiblingGap;
        first = false;

        const QSizeF size = nodeSize(n);
        const double bandStart = cursor;

        // 1. Children chains side by side on the next row.
        double childX = bandStart;
        double childrenRight = bandStart;
        double firstHeadCenter = 0.0, lastHeadCenter = 0.0;
        bool anyChild = false;
        for (const auto &child : n->children) {
            if (!child) continue;
            if (anyChild) childX += kChildGap;
            childrenRight = layoutChain(child.get(), childX, depth + 1, rects);
            const double headCenter = rects.value(child.get()).center().x();
            if (!anyChild) firstHeadCenter = headCenter;
            lastHeadCenter = headCenter;
            childX = childrenRight;
            anyChild = true;
        }

        // 2. Centre over the heads of the child chains.
        double left = anyChild ? (firstHeadCenter + lastHeadCenter) / 2.0 - size.width() / 2.0
                               : bandStart;

        // 3. Never start left of our band: push the children right instead.
        if (left < bandStart) {
            const double dx = bandStart - left;
            for (const auto &child : n->children) {
                if (child) shiftChain(child.get(), dx, rects);
            }
            childrenRight += dx;
            left = bandStart;
        }

        rects.insert(n, QRectF(left, rowY(depth), size.width(), size.height()));

        // 4. The next sibling goes after this node's whole subtree.
        cursor = std::max(childrenRight, left + size.width());
    }
    return cursor;
}

void SyntaxTreeView::shiftChain(const TreeNode *node, double dx, RectMap &rects) const {
    for (const TreeNode *n = node; n; n = n->sibling.get()) {
        auto it = rects.find(n);
        if (it != rects.end()) it->translate(dx, 0);
        for (const auto &child : n->children) {
            if (child) shiftChain(child.get(), dx, rects);
        }
    }
}

// -----------------------------------------------------------------------------
//  Drawing
// -----------------------------------------------------------------------------

void SyntaxTreeView::drawChain(const TreeNode *node, const RectMap &rects) {
    const QPen childPen(QColor(Theme::COLOR_TREE_EDGE), 1.6);
    const QPen siblingPen(QColor(Theme::COLOR_TREE_SIBLING_EDGE), 1.6);

    for (const TreeNode *n = node; n; n = n->sibling.get()) {
        const QRectF rect = rects.value(n);
        drawNode(n, rect);

        // Parent -> child edges (to the first node of every child chain).
        for (const auto &child : n->children) {
            if (!child) continue;
            const QRectF c = rects.value(child.get());
            auto *edge = m_scene->addLine(QLineF(QPointF(rect.center().x(), rect.bottom()),
                                                 QPointF(c.center().x(), c.top())), childPen);
            edge->setZValue(0);
            drawChain(child.get(), rects);
        }

        // Horizontal sibling link to the next statement of the sequence.
        if (n->sibling) {
            const QRectF s = rects.value(n->sibling.get());
            auto *link = m_scene->addLine(QLineF(QPointF(rect.right(), rect.center().y()),
                                                 QPointF(s.left(), s.center().y())), siblingPen);
            link->setZValue(0);
        }
    }
}

QGraphicsItem *SyntaxTreeView::drawNode(const TreeNode *node, const QRectF &rect) {
    const QColor accent = accentFor(node);
    QColor fill = accent;
    fill.setAlpha(34);
    QPen border(accent, 1.6);

    QAbstractGraphicsShapeItem *shape = nullptr;
    if (node->isStatement()) {
        QPainterPath path;
        path.addRoundedRect(rect, 5, 5);
        shape = m_scene->addPath(path, border, QBrush(QColor(Theme::COLOR_SURFACE_LOW)));
    } else {
        shape = m_scene->addEllipse(rect, border, QBrush(QColor(Theme::COLOR_SURFACE_LOW)));
    }
    shape->setZValue(1);
    shape->setData(kLineRole, node->line);

    // Tinted overlay on top of the opaque base so lines never show through.
    QAbstractGraphicsShapeItem *tint = nullptr;
    if (node->isStatement()) {
        QPainterPath path;
        path.addRoundedRect(rect, 5, 5);
        tint = new QGraphicsPathItem(path, shape);
    } else {
        tint = new QGraphicsEllipseItem(rect, shape);
    }
    tint->setPen(Qt::NoPen);
    tint->setBrush(fill);

    const QString title = QString::fromStdString(nodeTitle(*node));
    const QString attr = QString::fromStdString(nodeAttrText(*node));

    auto *titleItem = new QGraphicsSimpleTextItem(title, shape);
    titleItem->setFont(titleFont());
    titleItem->setBrush(accent);

    const QRectF tb = titleItem->boundingRect();
    if (attr.isEmpty()) {
        titleItem->setPos(rect.center().x() - tb.width() / 2, rect.center().y() - tb.height() / 2);
    } else {
        auto *attrItem = new QGraphicsSimpleTextItem(attr, shape);
        attrItem->setFont(attrFont());
        attrItem->setBrush(QColor(Theme::COLOR_TEXT));
        const QRectF ab = attrItem->boundingRect();
        const double total = tb.height() + ab.height() - 2;
        const double top = rect.center().y() - total / 2;
        titleItem->setPos(rect.center().x() - tb.width() / 2, top);
        attrItem->setPos(rect.center().x() - ab.width() / 2, top + tb.height() - 2);
    }

    QString kind = node->isStatement() ? "Statement" : "Expression";
    shape->setToolTip(QString("<b>%1</b> %2<br>%3 node · token-list line %4<br><i>Click to show it in the input</i>")
                          .arg(title.toHtmlEscaped(), attr.toHtmlEscaped(), kind)
                          .arg(node->line));
    shape->setCursor(Qt::PointingHandCursor);
    return shape;
}
