#include "ui/map_widget.h"
#include "ui/settings/program_scale.h"
#include "ui/settings/scaled_sizes.h"
#include "ui/language_switch.h"
#include "ui/settings/program_scale.h"

#include "core/age_text.h"
#include "core/filter_run.h"
#include "core/partition_space.h"
#include "core/scanner.h"
#include "core/size_text.h"
#include "ui/app_settings.h"
#include "ui/map_colours.h"

#include <QContextMenuEvent>
#include <QDateTime>
#include <QLinearGradient>
#include <QHelpEvent>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>
#include <QResizeEvent>

// --- Version ------------------------------------------------------------
// map_widget.cpp 1.0.30

// --- Version history ----------------------------------------------------
// v1.0.30: Everything on the map scales with the UI scaling: font, headers, padding, minimum size, bar, lines (the owner, Q54)
// v1.0.29: Every text through tr(); the number of items with its plural form; redrawn on a change of language
// v0.3.24: The detail level stops at the deepest level below the focus
// v0.2.20: Changed settings reach an open map; DynaSmooth: fewer frames while the person does nothing
// v0.2.19: A snapshot shows no free or unknown space: the disk of today is not the snapshot's
// v0.2.17: Elements changed on the disk are drawn briefly in the hover colour
// v0.1.15: A new scan's tree: the hover, selection and zoom start over
// v0.1.14: The right-click menu's request; the colour tags' triangles
// v0.1.13: The sizes, faded parts and bold headers of an applied filter
// v0.0.10: The File Classes style; the free and unknown space blocks
// v0.0.9: Hover and halo, tooltips, selection, the zoom animation, the mouse's side buttons
// v0.0.8: Initial release

namespace {
const QColor barColour(0x10, 0xb0, 0x10);
const QColor barBackground(0xc0, 0xc0, 0xc0);
const QColor selectionFrame(0x40, 0x40, 0x40);
constexpr double hoverLightness = 0.7;  // a file #80aad8 becomes about #dbe9f8 (5.3.1)

QColor lightened(const QColor& colour, double amount)
{
    if (amount <= 0)
        return colour;
    auto channel = [amount](int value) { return static_cast<int>(value + (255 - value) * amount + 0.5); };
    return QColor(channel(colour.red()), channel(colour.green()), channel(colour.blue()));
}
}

MapWidget::MapWidget(const AppSettings& settings, QWidget* parent)
    : QWidget(parent), m_settings(settings), m_detailLevel(settings.initialDetailLevel)
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    // The words drawn on the map ("Free space") are drawn again in the new language
    chrono_disk_map::showTranslated(this, [this] { refresh(); });
    // Everything on the map scales with the UI scaling: laid out and drawn again at a change of scale (the owner, Q54)
    chrono_disk_map::whenScaled(this, [this] { refresh(); });
    chrono_disk_map::setScaledMinimumWidth(this, 40);
    chrono_disk_map::setScaledMinimumHeight(this, 40);
    setMouseTracking(true);
    m_fileClassesStyle = settings.defaultViewStyle == 1;
    m_showFreeSpace = settings.showFreeSpaceOnNewViews;
    m_showUnknownSpace = settings.showUnknownSpaceOnNewViews;
    readClassColours();
    connect(&m_frameTimer, &QTimer::timeout, this, &MapWidget::checkForChanges);
    connect(&m_zoomTimer, &QTimer::timeout, this, [this] { update(); });
    m_flashClock.start();
    m_flashTimer.setInterval(100);
    connect(&m_flashTimer, &QTimer::timeout, this, [this] {
        const qint64 now = m_flashClock.elapsed();
        m_flashUntil.removeIf([now](const auto& flash) { return flash.value() <= now; });
        if (m_flashUntil.isEmpty())
            m_flashTimer.stop();
        update();
    });
}

void MapWidget::setScan(Scanner* scanner, NodeIndex focus)
{
    m_scanner = scanner;
    m_focus = focus;
    // Also for a new tree of the same scan: nothing of the old one is kept
    m_hovered = noNode;
    m_selected = noNode;
    m_zooming = false;
    m_flashUntil.clear();
    m_zoomTimer.stop();
    m_frameTimer.start(1000 / std::max(1, m_settings.framesPerSecond()));
    refresh();
}

void MapWidget::setDetailLevel(int level)
{
    m_detailLevel = std::clamp(level, 1, 15);
    refresh();
}

int MapWidget::maximumDetailLevel() const
{
    // While the scan runs the depth is not known yet: up to 15, as before; the scan's end fits the level
    if (!m_scanner || !m_scanner->tree() || m_focus == noNode || m_scanner->isScanning())
        return 15;
    return std::clamp<int>(m_scanner->tree()->node(m_focus).levelsBelow, 1, 15);
}

void MapWidget::fitDetailLevel()
{
    // While the scan runs the depth below the focus still grows: the level is only brought down once it is known
    if (m_scanner && !m_scanner->isScanning() && m_detailLevel > maximumDetailLevel()) {
        m_detailLevel = maximumDetailLevel();
        refresh();
    }
}

void MapWidget::setFileClassesStyle(bool on)
{
    m_fileClassesStyle = on;
    refresh();
}

void MapWidget::setShowFreeSpace(bool on)
{
    m_showFreeSpace = on;
    refresh();
}

void MapWidget::setShowUnknownSpace(bool on)
{
    m_showUnknownSpace = on;
    refresh();
}

void MapWidget::readClassColours()
{
    m_classColours.clear();
    m_executableColour = QColor();
    for (const FileClass& fileClass : m_settings.fileClasses) {
        for (const QString& extension : fileClass.extensions)
            m_classColours.insert(extension.trimmed().toLower(), fileClass.colour);
        if (fileClass.executables)
            m_executableColour = fileClass.colour;
    }
}

void MapWidget::settingsChanged()
{
    // Colours, sizes, contrast and the frame rate as now set; the view's own toggles and detail level stay
    readClassColours();
    if (m_frameTimer.isActive())
        m_frameTimer.start(1000 / std::max(1, m_settings.framesPerSecond()));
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
    // DynaSmooth (14.2): after two seconds without the mouse, a growing tree is drawn at a quarter of the frame rate
    constexpr qint64 idleMilliseconds = 2000;
    if (m_settings.dynaSmooth && m_flashClock.elapsed() - m_lastInteraction > idleMilliseconds
        && (++m_idleFrames % 4) != 0)
        return;
    // While the scan runs the tree grows: draw again when it changed, at most once a frame (SPECIFICATION.md 4.1)
    if (m_scanner && m_scanner->tree() && m_scanner->tree()->revision() != m_drawnRevision)
        refresh();
    // While the filter works its way through the tree, the map redraws as it goes (8.3)
    else if (m_filterRun && m_filterRun->revision() != m_drawnFilterRevision)
        refresh();
}

void MapWidget::setFilterRun(const FilterRun* run)
{
    m_filterRun = run;
    refresh();
}

qint64 MapWidget::shownSize(NodeIndex node) const
{
    if (m_filterRun && m_filterRun->isActive())
        return m_filterRun->shownSize(node);
    return m_scanner->tree()->node(node).diskSize;
}

int MapWidget::barWidth() const
{
    return chrono_disk_map::scaledSize(barWidthAtFullSize);
}

double MapWidget::atScale(double size)
{
    return size * chrono_disk_map::programScale() / 100.0;
}

QFont MapWidget::elementFont() const
{
    QFont font = chrono_disk_map::programFontAtFullSize();
    font.setPointSizeF(m_settings.fontPointSize());
    return chrono_disk_map::scaledFont(font);
}

int MapWidget::lineWidth()
{
    return chrono_disk_map::scaledSize(1);
}

QRectF MapWidget::frameOf(const QRectF& rect)
{
    // A line of width w is drawn half on each side of its place: moved in so the whole line stays inside the block
    const int width = lineWidth();
    return rect.adjusted(width / 2, width / 2, -(width + 1) / 2, -(width + 1) / 2);
}

LayoutSettings MapWidget::layoutSettings() const
{
    LayoutSettings settings;
    settings.detailLevel = m_detailLevel;
    settings.minimumSize = atScale(m_settings.minimumPixels());
    settings.proportion = m_settings.proportion();
    settings.sortItems = m_settings.sortItems;
    settings.headerHeight = QFontMetricsF(font()).height() + 1;
    settings.padding = atScale(2);
    if (m_filterRun)
        settings.shownSizes = m_filterRun->shownSizes();
    return settings;
}

LayoutSettings MapWidget::layoutSettingsWithSpace() const
{
    LayoutSettings settings = layoutSettings();
    // The free and unknown space only when the focus is the top folder of a partition (chapter 11); read once a layout
    const FileTree* tree = m_scanner ? m_scanner->tree() : nullptr;
    if (tree && !m_scanner->isSnapshot() && m_focus != noNode && (tree->node(m_focus).flags & NodeFlag::mountPoint)
        && (m_showFreeSpace || m_showUnknownSpace) && !settings.shownSizes) {
        const PartitionSpace space = partitionSpace(tree->pathBytes(m_focus));
        if (space.known) {
            if (m_showFreeSpace)
                settings.freeSpace = space.free;
            if (m_showUnknownSpace)  // the used space the scan did not reach
                settings.unknownSpace = std::max<qint64>(0, space.used - tree->node(m_focus).diskSize);
        }
    }
    return settings;
}

const MapLayout& MapWidget::layout()
{
    if (!m_layoutValid) {
        const FileTree* tree = m_scanner ? m_scanner->tree() : nullptr;
        const QRectF area(barWidth(), 0, width() - barWidth(), height());
        m_layout = tree ? layoutMap(*tree, m_focus, area, layoutSettingsWithSpace()) : MapLayout{};
        m_drawnRevision = tree ? tree->revision() : 0;
        m_drawnFilterRevision = m_filterRun ? m_filterRun->revision() : 0;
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
    const FileTree& tree = *m_scanner->tree();
    const Node& item = tree.node(node);
    if (item.flags & NodeFlag::mountPoint)
        return m_settings.driveColour;
    if (item.isFolder())
        return m_settings.folderColour;
    if (m_fileClassesStyle) {
        // File Classes: the colour of the class of its extension; files of no class keep the default (10.3)
        const QString name = tree.name(node);
        const qsizetype dot = name.lastIndexOf(QLatin1Char('.'));
        if (dot > 0) {
            const auto found = m_classColours.constFind(name.mid(dot + 1).toLower());
            if (found != m_classColours.cend())
                return *found;
        }
        if ((item.flags & NodeFlag::executable) && m_executableColour.isValid())
            return m_executableColour;
    }
    return m_settings.fileColour;
}

QString MapWidget::headerText(NodeIndex node, bool focus) const
{
    const FileTree& tree = *m_scanner->tree();
    // The focus at the top of the scan shows its path; every other folder its name (5.1.3)
    const QString name = (focus && node == tree.root()) ? tree.path(node) : tree.name(node);
    return name + QStringLiteral(" - ") + sizeText(shownSize(node));
}

void MapWidget::drawCentredText(QPainter& painter, const QRectF& rect, NodeIndex node) const
{
    const FileTree& tree = *m_scanner->tree();
    drawCentredLines(painter, rect, tree.name(node), sizeText(shownSize(node)));
}

void MapWidget::drawCentredLines(QPainter& painter, const QRectF& rect, const QString& name,
                                 const QString& size) const
{
    const QFontMetricsF metrics(painter.font());
    if (rect.height() < metrics.height() || rect.width() < metrics.averageCharWidth() * 2)
        return;  // too small for text (5.2.3)
    painter.save();
    painter.setClipRect(rect.adjusted(1, 1, -1, -1));
    // Cut off at the block's edge, without "..."
    if (rect.height() >= metrics.height() * 2)
        painter.drawText(rect, Qt::AlignCenter, name + QLatin1Char('\n') + size);
    else
        painter.drawText(rect, Qt::AlignCenter, name);
    painter.restore();
}

void MapWidget::renderMap()
{
    const qreal ratio = devicePixelRatioF();
    m_picture = QPixmap(size() * ratio);
    m_picture.setDevicePixelRatio(ratio);
    m_picture.fill(palette().window().color());
    QPainter painter(&m_picture);
    QFont small = elementFont();
    painter.setFont(small);

    // The bar at the left: how much of the whole scan the focus holds (5.1.2)
    painter.fillRect(QRect(0, 0, barWidth(), height()), barBackground);
    const FileTree* tree = m_scanner ? m_scanner->tree() : nullptr;
    if (tree && m_focus != noNode && shownSize(tree->root()) > 0) {
        const double share = static_cast<double>(shownSize(m_focus)) / static_cast<double>(shownSize(tree->root()));
        const int filled = static_cast<int>(height() * std::clamp(share, 0.0, 1.0) + 0.5);
        painter.fillRect(QRect(0, height() - filled, barWidth(), filled), barColour);
    }
    if (!tree)
        return;

    drawBlocks(painter, layout());
}

void MapWidget::drawBlocks(QPainter& painter, const MapLayout& layout) const
{
    for (const MapBlock& block : layout.blocks)
        drawBlock(painter, block, 0, false);
    // The tags on the blocks of the tagged elements only, not on what is inside a tagged folder (9.4)
    for (const MapBlock& block : layout.blocks)
        if (block.node != noNode && m_scanner->tree()->node(block.node).tag())
            drawTag(painter, block.rect, m_scanner->tree()->node(block.node).tag());
    // The parts the filter has not reached yet are drawn faded (8.3): each topmost such block, with all inside it
    if (m_filterRun && m_filterRun->isFiltering()) {
        for (const MapBlock& block : layout.blocks) {
            if (block.node == noNode || !m_filterRun->isPending(block.node))
                continue;
            const bool parentPending = block.parentBlock >= 0 && layout.blocks[block.parentBlock].node != noNode
                                       && m_filterRun->isPending(layout.blocks[block.parentBlock].node);
            if (!parentPending)
                painter.fillRect(block.rect, QColor(255, 255, 255, 140));
        }
    }
}

void MapWidget::drawBlock(QPainter& painter, const MapBlock& block, double lighten, bool headerOnly) const
{
    const QRectF rect = block.rect;
    if (block.kind == MapBlock::Kind::freeSpace || block.kind == MapBlock::Kind::unknownSpace) {
        // "Free space" and "Unknown space", laid out like a file (chapter 11)
        const bool free = block.kind == MapBlock::Kind::freeSpace;
        const BlockColours colours = fileColours(free ? m_settings.freeSpaceColour : m_settings.unknownSpaceColour,
                                                 block.level, m_settings.levelContrast, m_settings.borderContrast);
        painter.fillRect(rect, colours.fill);
        painter.setPen(QPen(colours.border, lineWidth()));
        painter.drawRect(frameOf(rect));
        painter.setPen(free ? Qt::white : Qt::black);
        drawCentredLines(painter, rect, free ? tr("Free space") : tr("Unknown space"),
                         sizeText(block.size));
        return;
    }
    const LayoutSettings settings = layoutSettings();
    const QFontMetricsF metrics(painter.font());
    const QColor base = baseColour(block.node);
    const bool isFile = block.kind == MapBlock::Kind::file;
    BlockColours colours = isFile
        ? fileColours(base, block.level, m_settings.levelContrast, m_settings.borderContrast)
        : folderColours(base, block.level, m_settings.levelContrast, m_settings.borderContrast);
    colours.fill = lightened(colours.fill, lighten);
    if (block.kind == MapBlock::Kind::openFolder) {
        const QRectF header(rect.left(), rect.top(), rect.width(), settings.headerHeight);
        if (!headerOnly) {
            painter.fillRect(rect, colours.background);
            if (block.level > 0) {
                // The folder's edges are in its colour too, around its content (5.2.2)
                const QRectF inside = contentRect(rect, settings);
                painter.fillRect(QRectF(rect.left(), inside.top(), inside.left() - rect.left(), inside.height()),
                                 colours.fill);
                painter.fillRect(QRectF(inside.right(), inside.top(), rect.right() - inside.right(), inside.height()),
                                 colours.fill);
                painter.fillRect(QRectF(rect.left(), inside.bottom(), rect.width(), rect.bottom() - inside.bottom()),
                                 colours.fill);
                painter.setPen(QPen(colours.border, lineWidth()));
                painter.drawRect(inside.adjusted(-1, -1, lineWidth() / 2, lineWidth() / 2));
            }
        }
        painter.fillRect(header, colours.fill);
        if (block.level > 0) {
            painter.setPen(QPen(colours.border, lineWidth()));
            painter.drawRect(frameOf(rect));
        }
        painter.setPen(Qt::black);
        const QRectF textRect = header.adjusted(atScale(3), 0, -atScale(3), 0);
        // A folder that meets a folder condition of the filter has a bold header (8.6.7)
        const bool bold = m_filterRun && m_filterRun->isActive() && m_filterRun->isMatchingFolder(block.node);
        painter.save();
        if (bold) {
            QFont boldFont = painter.font();
            boldFont.setBold(true);
            painter.setFont(boldFont);
        }
        const QFontMetricsF headerMetrics(painter.font());
        painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                         headerMetrics.elidedText(headerText(block.node, block.level == 0), Qt::ElideRight,
                                                  textRect.width()));
        painter.restore();
    } else {
        painter.fillRect(rect, colours.fill);
        painter.setPen(QPen(colours.border, lineWidth()));
        painter.drawRect(frameOf(rect));
        painter.setPen(Qt::black);
        drawCentredText(painter, rect, block.node);
    }
}

void MapWidget::paintEvent(QPaintEvent*)
{
    if (!m_pictureValid) {
        renderMap();
        m_pictureValid = true;
    }
    QPainter painter(this);
    if (m_zooming) {
        drawZoom(painter);
        return;
    }
    painter.drawPixmap(0, 0, m_picture);
    drawHoverAndSelection(painter);
}

void MapWidget::flashElements(const QList<NodeIndex>& nodes)
{
    constexpr qint64 flashMilliseconds = 1000;
    const qint64 until = m_flashClock.elapsed() + flashMilliseconds;
    for (const NodeIndex node : nodes)
        m_flashUntil.insert(node, until);
    if (!m_flashTimer.isActive())
        m_flashTimer.start();
    update();
}

QRectF MapWidget::mapArea() const
{
    return QRectF(barWidth(), 0, width() - barWidth(), height());
}

int MapWidget::blockIndexOf(NodeIndex node)
{
    if (node == noNode)
        return -1;
    const MapLayout& current = layout();
    for (std::size_t index = 0; index < current.blocks.size(); ++index) {
        if (current.blocks[index].node == node)
            return static_cast<int>(index);
    }
    return -1;
}

NodeIndex MapWidget::nodeAt(const QPointF& point)
{
    const int index = layout().blockAt(point);
    return index < 0 ? noNode : layout().blocks[static_cast<std::size_t>(index)].node;
}

void MapWidget::drawHoverAndSelection(QPainter& painter)
{
    if (!m_scanner || !m_scanner->tree())
        return;
    QFont small = elementFont();
    painter.setFont(small);
    const MapLayout& current = layout();
    // Elements just changed on the disk: in the hover colour for a moment (4.6)
    if (!m_flashUntil.isEmpty()) {
        for (const MapBlock& block : current.blocks)
            if (block.node != noNode && m_flashUntil.contains(block.node) && &block != &current.blocks.front())
                drawBlock(painter, block, hoverLightness, block.kind == MapBlock::Kind::openFolder);
    }
    // Hover: the block under the pointer lighter, and its folders above it a little less per level (5.3.1)
    const int hoveredIndex = m_settings.mouseHover ? blockIndexOf(m_hovered) : -1;
    if (hoveredIndex > 0) {
        const MapBlock& block = current.blocks[static_cast<std::size_t>(hoveredIndex)];
        drawBlock(painter, block, hoverLightness, block.kind == MapBlock::Kind::openFolder);
        const int levels = m_settings.haloLevelCount();
        int parent = block.parentBlock;
        for (int step = 1; step <= levels && parent > 0; ++step) {
            const MapBlock& folder = current.blocks[static_cast<std::size_t>(parent)];
            drawBlock(painter, folder, hoverLightness * (1.0 - static_cast<double>(step) / (levels + 1)), true);
            parent = folder.parentBlock;
        }
    }
    // Selection: white, a dark frame and, with "Drop shadow", a shadow to the right and below (5.3.3)
    const int selectedIndex = blockIndexOf(m_selected);
    if (selectedIndex > 0) {
        const MapBlock& block = current.blocks[static_cast<std::size_t>(selectedIndex)];
        QRectF rect = block.rect;
        if (block.kind == MapBlock::Kind::openFolder) {
            rect.setHeight(layoutSettings().headerHeight);  // a folder: a white header and frame, its content unchanged
            painter.setPen(QPen(selectionFrame, lineWidth()));
            painter.drawRect(frameOf(block.rect));
        } else if (m_settings.dropShadow) {
            painter.fillRect(rect.translated(atScale(3), atScale(3)), QColor(0, 0, 0, 80));
        }
        painter.fillRect(rect, Qt::white);
        painter.setPen(QPen(selectionFrame, lineWidth()));
        painter.drawRect(frameOf(rect));
        painter.setPen(Qt::black);
        if (block.kind == MapBlock::Kind::openFolder) {
            const QRectF textRect = rect.adjusted(atScale(3), 0, -atScale(3), 0);
            painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                             QFontMetricsF(small).elidedText(headerText(block.node, false), Qt::ElideRight,
                                                             textRect.width()));
        } else {
            drawCentredText(painter, rect, block.node);
        }
    }
}

void MapWidget::setSelected(NodeIndex node)
{
    m_selected = node;
    update();
}

void MapWidget::setFocusNode(NodeIndex focus, bool animate)
{
    // A new focus ends an animation that is still running; a new zoom starts from what the map shows now
    m_zooming = false;
    m_zoomTimer.stop();
    const int duration = m_settings.zoomMilliseconds();
    const int index = blockIndexOf(focus);
    if (animate && duration > 0 && index > 0) {
        // The block of the new focus grows from where it is to the whole map
        m_zoomStart = layout().blocks[static_cast<std::size_t>(index)].rect;
        m_zoomFrom = m_picture;
        m_zooming = true;
        m_zoomClock.start();
        m_zoomTimer.start(1000 / std::max(1, m_settings.framesPerSecond()));
    }
    m_focus = focus;
    m_hovered = noNode;
    if (m_zooming)
        m_zoomSettings = layoutSettingsWithSpace();  // of the new focus, for DynaZoom
    fitDetailLevel();
    refresh();
}

void MapWidget::drawZoom(QPainter& painter)
{
    const double duration = std::max(1, m_settings.zoomMilliseconds());
    const double progress = std::min(1.0, m_zoomClock.elapsed() / duration);
    const QRectF end = mapArea();
    const QRectF now(m_zoomStart.left() + (end.left() - m_zoomStart.left()) * progress,
                     m_zoomStart.top() + (end.top() - m_zoomStart.top()) * progress,
                     m_zoomStart.width() + (end.width() - m_zoomStart.width()) * progress,
                     m_zoomStart.height() + (end.height() - m_zoomStart.height()) * progress);
    painter.drawPixmap(0, 0, m_zoomFrom);
    if (m_settings.dynaZoom && m_scanner && m_scanner->tree()) {
        // DynaZoom: the blocks are laid out again in the growing rectangle, so they re-arrange as it grows
        QFont small = elementFont();
        painter.setFont(small);
        painter.setClipRect(now);
        drawBlocks(painter, layoutMap(*m_scanner->tree(), m_focus, now, m_zoomSettings));
        painter.setClipping(false);
    } else {
        const qreal ratio = m_picture.devicePixelRatio();
        const QRectF source(end.left() * ratio, end.top() * ratio, end.width() * ratio, end.height() * ratio);
        painter.drawPixmap(now, m_picture, source);
    }
    if (progress >= 1.0) {
        m_zooming = false;
        m_zoomTimer.stop();
        update();
    }
}

QString MapWidget::toolTipText(NodeIndex node) const
{
    const FileTree& tree = *m_scanner->tree();
    const Node& item = tree.node(node);
    QStringList lines;
    lines << tree.name(node);
    if (item.isFolder()) {
        // Under a filter, the totals of what matches below it (8.2)
        const bool filtered = m_filterRun && m_filterRun->isActive();
        const qint64 length = filtered ? m_filterRun->shownLength(node) : item.size;
        const qint64 count = filtered ? m_filterRun->shownItemCount(node) : item.itemCount;
        lines << sizeText(length) + QStringLiteral(" [") + sizeText(shownSize(node)) + QStringLiteral("]");
        lines << tr("Containing: %Ln item(s)", nullptr, static_cast<int>(count));
        lines << tr("(Double click to zoom)");
        return lines.join(QLatin1Char('\n'));
    }
    lines << sizeText(item.size);
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const struct
    {
        const char* word;
        quint32 time;
    } moments[] = {{QT_TR_NOOP("Created"), item.createTime},
                   {QT_TR_NOOP("Modified"), item.modifyTime},
                   {QT_TR_NOOP("Accessed"), item.accessTime}};
    for (const auto& moment : moments) {
        QString line = tr("%1: ").arg(tr(moment.word));
        if (m_settings.tooltipAge)
            line += ageText(now - moment.time);
        if (m_settings.tooltipDateAndTime) {
            if (m_settings.tooltipAge)
                line += QStringLiteral(" - ");
            line += QLocale().toString(QDateTime::fromSecsSinceEpoch(moment.time), QLocale::ShortFormat);
        }
        if (m_settings.tooltipAge || m_settings.tooltipDateAndTime)
            lines << line;
    }
    return lines.join(QLatin1Char('\n'));
}

bool MapWidget::event(QEvent* event)
{
    if (event->type() == QEvent::ToolTip) {
        auto* help = static_cast<QHelpEvent*>(event);
        const NodeIndex node = m_scanner && m_scanner->tree() ? nodeAt(help->pos()) : noNode;
        if (node == noNode || node == m_focus) {
            QToolTip::hideText();
        } else {
            // Without "Keep open on change" the tooltip closes when the pointer leaves the block; with it, the map
            // changes the tooltip's text itself as the pointer moves (mouseMoveEvent)
            const int index = blockIndexOf(node);
            const QRect area = m_settings.tooltipKeepOpen || index < 0
                                   ? QRect()
                                   : layout().blocks[static_cast<std::size_t>(index)].rect.toRect();
            QToolTip::showText(help->globalPos(), toolTipText(node), this, area);
        }
        return true;
    }
    return QWidget::event(event);
}

void MapWidget::mouseMoveEvent(QMouseEvent* event)
{
    m_lastInteraction = m_flashClock.elapsed();
    if (!m_scanner || !m_scanner->tree() || m_zooming)
        return;
    const NodeIndex node = nodeAt(event->position());
    if (node == m_hovered)
        return;
    m_hovered = node;
    update();
    // "Keep open on change": an open tooltip follows the pointer from block to block (5.3.2)
    if (m_settings.tooltipKeepOpen && QToolTip::isVisible()) {
        if (node == noNode || node == m_focus)
            QToolTip::hideText();
        else
            QToolTip::showText(event->globalPosition().toPoint(), toolTipText(node), this);
    }
}

void MapWidget::leaveEvent(QEvent* event)
{
    QWidget::leaveEvent(event);
    m_hovered = noNode;
    update();
}

void MapWidget::mousePressEvent(QMouseEvent* event)
{
    m_lastInteraction = m_flashClock.elapsed();
    if (event->button() == Qt::BackButton) {
        emit backRequested();
        return;
    }
    if (event->button() == Qt::ForwardButton) {
        emit forwardRequested();
        return;
    }
    if (event->button() == Qt::LeftButton && m_scanner && m_scanner->tree()) {
        const NodeIndex node = nodeAt(event->position());
        setSelected(node == m_focus ? noNode : node);  // one block is selected at a time
    }
}

void MapWidget::contextMenuEvent(QContextMenuEvent* event)
{
    if (!m_scanner || !m_scanner->tree())
        return;
    // The element under the pointer is selected, and the view shows its menu (6.5); the free and unknown space
    // blocks have none
    const NodeIndex node = nodeAt(event->pos());
    if (node == noNode)
        return;
    setSelected(node == m_focus ? noNode : node);
    emit menuRequested(node, event->globalPos());
}

void MapWidget::drawTag(QPainter& painter, const QRectF& rect, int tag) const
{
    // A small triangle in the top-left corner, in the tag's colour fading towards the block's middle (9.3)
    static const QColor colours[] = {QColor(230, 30, 30), QColor(245, 215, 0), QColor(30, 180, 40),
                                     QColor(30, 90, 230)};
    const double side = std::min({atScale(14), rect.width(), rect.height()});
    if (tag < 1 || tag > 4 || side < 3)
        return;
    const QColor colour = colours[tag - 1];
    QColor clear = colour;
    clear.setAlpha(0);
    QLinearGradient fade(rect.topLeft(), rect.topLeft() + QPointF(side / 2, side / 2));
    fade.setColorAt(0, colour);
    fade.setColorAt(1, clear);
    const QPointF corner = rect.topLeft();
    const QPointF points[] = {corner, corner + QPointF(side, 0), corner + QPointF(0, side)};
    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(fade);
    painter.drawPolygon(points, 3);
    painter.restore();
}

void MapWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || !m_scanner || !m_scanner->tree())
        return;
    const NodeIndex node = nodeAt(event->position());
    // A folder zooms in; a file does nothing (5.3.4, 5.3.5)
    if (node != noNode && node != m_focus && m_scanner->tree()->node(node).isFolder())
        emit zoomRequested(node);
}
