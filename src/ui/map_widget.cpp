#include "ui/map_widget.h"

#include "core/scanner.h"
#include "core/size_text.h"
#include "ui/app_settings.h"
#include "ui/map_colours.h"

#include <QPainter>
#include <QResizeEvent>

// --- Version ------------------------------------------------------------
// map_widget.cpp 0.0.8

// --- Version history ----------------------------------------------------
// v0.0.8: Initial release

namespace {
const QColor barColour(0x10, 0xb0, 0x10);
const QColor barBackground(0xc0, 0xc0, 0xc0);
}

MapWidget::MapWidget(const AppSettings& settings, QWidget* parent)
    : QWidget(parent), m_settings(settings), m_detailLevel(settings.initialDetailLevel)
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMinimumSize(40, 40);
    connect(&m_frameTimer, &QTimer::timeout, this, &MapWidget::checkForChanges);
}

void MapWidget::setScan(Scanner* scanner, NodeIndex focus)
{
    m_scanner = scanner;
    m_focus = focus;
    m_frameTimer.start(1000 / std::max(1, m_settings.framesPerSecond()));
    refresh();
}

void MapWidget::setDetailLevel(int level)
{
    m_detailLevel = std::clamp(level, 1, 15);
    refresh();
}

void MapWidget::refresh()
{
    m_layoutValid = false;
    m_pictureValid = false;
    update();
}

void MapWidget::checkForChanges()
{
    // While the scan runs the tree grows: draw again when it changed, at most once a frame (SPECIFICATION.md 4.1)
    if (m_scanner && m_scanner->tree() && m_scanner->tree()->revision() != m_drawnRevision)
        refresh();
}

LayoutSettings MapWidget::layoutSettings() const
{
    LayoutSettings settings;
    settings.detailLevel = m_detailLevel;
    settings.minimumSize = m_settings.minimumPixels();
    settings.proportion = m_settings.proportion();
    settings.sortItems = m_settings.sortItems;
    settings.headerHeight = QFontMetricsF(font()).height() + 1;
    settings.padding = 2;
    return settings;
}

const MapLayout& MapWidget::layout()
{
    if (!m_layoutValid) {
        const FileTree* tree = m_scanner ? m_scanner->tree() : nullptr;
        const QRectF area(barWidth, 0, width() - barWidth, height());
        m_layout = tree ? layoutMap(*tree, m_focus, area, layoutSettings()) : MapLayout{};
        m_drawnRevision = tree ? tree->revision() : 0;
        m_layoutValid = true;
    }
    return m_layout;
}

void MapWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    refresh();
}

QColor MapWidget::baseColour(NodeIndex node) const
{
    const Node& item = m_scanner->tree()->node(node);
    if (item.flags & NodeFlag::mountPoint)
        return m_settings.driveColour;
    if (item.isFolder())
        return m_settings.folderColour;
    return m_settings.fileColour;
}

QString MapWidget::headerText(NodeIndex node, bool focus) const
{
    const FileTree& tree = *m_scanner->tree();
    // The focus at the top of the scan shows its path; every other folder its name (5.1.3)
    const QString name = (focus && node == tree.root()) ? tree.path(node) : tree.name(node);
    return name + QStringLiteral(" - ") + sizeText(tree.node(node).diskSize);
}

void MapWidget::drawCentredText(QPainter& painter, const QRectF& rect, NodeIndex node) const
{
    const QFontMetricsF metrics(painter.font());
    if (rect.height() < metrics.height() || rect.width() < metrics.averageCharWidth() * 2)
        return;  // too small for text (5.2.3)
    const FileTree& tree = *m_scanner->tree();
    const QString lines = tree.name(node) + QLatin1Char('\n') + sizeText(tree.node(node).diskSize);
    painter.save();
    painter.setClipRect(rect.adjusted(1, 1, -1, -1));
    // Cut off at the block's edge, without "..."
    if (rect.height() >= metrics.height() * 2)
        painter.drawText(rect, Qt::AlignCenter, lines);
    else
        painter.drawText(rect, Qt::AlignCenter, tree.name(node));
    painter.restore();
}

void MapWidget::renderMap()
{
    const qreal ratio = devicePixelRatioF();
    m_picture = QPixmap(size() * ratio);
    m_picture.setDevicePixelRatio(ratio);
    m_picture.fill(palette().window().color());
    QPainter painter(&m_picture);
    QFont small = font();
    small.setPointSizeF(m_settings.fontPointSize());
    painter.setFont(small);

    // The bar at the left: how much of the whole scan the focus holds (5.1.2)
    painter.fillRect(QRect(0, 0, barWidth, height()), barBackground);
    const FileTree* tree = m_scanner ? m_scanner->tree() : nullptr;
    if (tree && m_focus != noNode && tree->node(tree->root()).diskSize > 0) {
        const double share = static_cast<double>(tree->node(m_focus).diskSize)
                             / static_cast<double>(tree->node(tree->root()).diskSize);
        const int filled = static_cast<int>(height() * std::clamp(share, 0.0, 1.0) + 0.5);
        painter.fillRect(QRect(0, height() - filled, barWidth, filled), barColour);
    }
    if (!tree)
        return;

    const LayoutSettings settings = layoutSettings();
    const QFontMetricsF metrics(small);
    for (const MapBlock& block : layout().blocks) {
        const QRectF rect = block.rect;
        const QColor base = baseColour(block.node);
        const bool isFile = block.kind == MapBlock::Kind::file;
        const BlockColours colours = isFile
            ? fileColours(base, block.level, m_settings.levelContrast, m_settings.borderContrast)
            : folderColours(base, block.level, m_settings.levelContrast, m_settings.borderContrast);
        if (block.kind == MapBlock::Kind::openFolder) {
            const QRectF header(rect.left(), rect.top(), rect.width(), settings.headerHeight);
            painter.fillRect(rect, colours.background);
            painter.fillRect(block.level == 0 ? header : rect.adjusted(0, 0, 0, settings.headerHeight - rect.height()),
                             colours.fill);
            if (block.level > 0) {
                // The folder's edges are in its colour too, around its content (5.2.2)
                const QRectF inside = contentRect(rect, settings);
                painter.fillRect(QRectF(rect.left(), inside.top(), inside.left() - rect.left(), inside.height()),
                                 colours.fill);
                painter.fillRect(QRectF(inside.right(), inside.top(), rect.right() - inside.right(), inside.height()),
                                 colours.fill);
                painter.fillRect(QRectF(rect.left(), inside.bottom(), rect.width(), rect.bottom() - inside.bottom()),
                                 colours.fill);
                painter.setPen(colours.border);
                painter.drawRect(rect.adjusted(0, 0, -1, -1));
                const QRectF inner = inside.adjusted(-1, -1, 0, 0);
                painter.setPen(colours.border);
                painter.drawRect(inner);
            }
            painter.setPen(Qt::black);
            const QRectF textRect = header.adjusted(3, 0, -3, 0);
            painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                             metrics.elidedText(headerText(block.node, block.level == 0), Qt::ElideRight,
                                                textRect.width()));
        } else {
            painter.fillRect(rect, colours.fill);
            painter.setPen(colours.border);
            painter.drawRect(rect.adjusted(0, 0, -1, -1));
            painter.setPen(Qt::black);
            drawCentredText(painter, rect, block.node);
        }
    }
}

void MapWidget::paintEvent(QPaintEvent*)
{
    if (!m_pictureValid) {
        renderMap();
        m_pictureValid = true;
    }
    QPainter painter(this);
    painter.drawPixmap(0, 0, m_picture);
}
