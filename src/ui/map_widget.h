#pragma once

#include "core/map_layout.h"

#include <QElapsedTimer>
#include <QHash>
#include <QPixmap>
#include <QTimer>
#include <QWidget>

// --- Version ------------------------------------------------------------
// map_widget.h 1.0.30

// --- Version history ----------------------------------------------------
// v1.0.30: The bar's width, the element font and the lines in the UI scaling in use
// v0.3.24: The detail level stops at the deepest level below the focus
// v0.2.20: Changed settings reach an open map
// v0.2.17: Elements changed on the disk are drawn briefly in the hover colour
// v0.1.15: A new scan's tree: the hover, selection and zoom start over
// v0.1.14: The right-click menu's request; the colour tags' triangles
// v0.1.13: The sizes, faded parts and bold headers of an applied filter
// v0.0.10: The File Classes style; the free and unknown space blocks
// v0.0.9: Hover and halo, tooltips, selection, the zoom animation, the mouse's side buttons
// v0.0.8: Initial release

struct AppSettings;
class FilterRun;
class Scanner;

// The map of one view (SPECIFICATION.md 5.1, 5.2): the green bar at the left, the focus's header across the top, and
// the blocks of the focus and what is below it. While its scan runs, it is drawn again at the animation frame rate.
class MapWidget : public QWidget
{
    Q_OBJECT

public:
    MapWidget(const AppSettings& settings, QWidget* parent = nullptr);

    void setScan(Scanner* scanner, NodeIndex focus);
    NodeIndex focus() const { return m_focus; }
    // Changes the focus; with animate, the block of the new focus grows to fill the map (SPECIFICATION.md 5.3.4)
    void setFocusNode(NodeIndex focus, bool animate);
    NodeIndex selected() const { return m_selected; }
    void setSelected(NodeIndex node);
    NodeIndex hovered() const { return m_hovered; }
    // The colour style and the special blocks of this view (SPECIFICATION.md chapters 10, 11)
    bool fileClassesStyle() const { return m_fileClassesStyle; }
    void setFileClassesStyle(bool on);
    bool showFreeSpace() const { return m_showFreeSpace; }
    void setShowFreeSpace(bool on);
    bool showUnknownSpace() const { return m_showUnknownSpace; }
    void setShowUnknownSpace(bool on);
    // The colour a node is drawn in before shading by level: drive, folder, file class or file
    QColor baseColour(NodeIndex node) const;
    QString toolTipText(NodeIndex node) const;
    int detailLevel() const { return m_detailLevel; }
    void setDetailLevel(int level);
    // The deepest level below the focus that has anything to draw (1 to 15): More detail stops there
    int maximumDetailLevel() const;
    bool canAddDetail() const { return m_detailLevel < maximumDetailLevel(); }
    // Once the tree below the focus is complete, a level beyond what it holds comes down to it, so every Less detail
    // changes the picture
    void fitDetailLevel();
    const MapLayout& layout();
    // Draws again from the tree, after the tree or a setting changed
    void refresh();
    // Edit > Configure changed the settings: draws with them at once
    void settingsChanged();
    // The filter of this view (chapter 8); none shows every element at its full size
    void setFilterRun(const FilterRun* run);
    // The size on disk an element shows: under the filter, the size of what matches
    qint64 shownSize(NodeIndex node) const;
    // Draws these elements briefly in the hover colour: they changed on the disk (SPECIFICATION.md 4.6)
    void flashElements(const QList<NodeIndex>& nodes);

    static constexpr int barWidthAtFullSize = 6;
    // The bar's width in the UI scaling in use (application-requirements.md 10)
    int barWidth() const;

signals:
    void zoomRequested(NodeIndex folder);
    void backRequested();
    void forwardRequested();
    // A right-click on an element (noNode: on no element) at a place on the screen
    void menuRequested(NodeIndex node, const QPoint& globalPosition);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    bool event(QEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    // A size at 100% in the UI scaling in use, unrounded, for the map's own drawing
    static double atScale(double size);
    // The element font: the "Element font size" setting at 100%, scaled exactly
    QFont elementFont() const;
    // The width of the map's lines, and a rectangle's frame drawn inside it with that width
    static int lineWidth();
    static QRectF frameOf(const QRectF& rect);
    void checkForChanges();
    void renderMap();
    void drawBlocks(QPainter& painter, const MapLayout& layout) const;
    // Draws one block; lighten (0 to 1) mixes its colours with white; headerOnly draws only an open folder's header
    void drawBlock(QPainter& painter, const MapBlock& block, double lighten, bool headerOnly) const;
    void drawHoverAndSelection(QPainter& painter);
    void drawTag(QPainter& painter, const QRectF& rect, int tag) const;
    void drawZoom(QPainter& painter);
    int blockIndexOf(NodeIndex node);
    NodeIndex nodeAt(const QPointF& point);
    QRectF mapArea() const;
    LayoutSettings layoutSettings() const;
    LayoutSettings layoutSettingsWithSpace() const;  // with the free and unknown space of a partition's focus
    QString headerText(NodeIndex node, bool focus) const;
    void drawCentredText(QPainter& painter, const QRectF& rect, NodeIndex node) const;
    void drawCentredLines(QPainter& painter, const QRectF& rect, const QString& name, const QString& size) const;

    const AppSettings& m_settings;
    Scanner* m_scanner = nullptr;
    NodeIndex m_focus = noNode;
    int m_detailLevel = 3;
    MapLayout m_layout;
    bool m_layoutValid = false;
    QPixmap m_picture;
    bool m_pictureValid = false;
    quint64 m_drawnRevision = 0;
    const FilterRun* m_filterRun = nullptr;
    quint64 m_drawnFilterRevision = 0;
    QTimer m_frameTimer;
    bool m_fileClassesStyle = false;
    bool m_showFreeSpace = false;
    bool m_showUnknownSpace = false;
    void readClassColours();
    QHash<QString, QColor> m_classColours;      // by extension, lower case
    QColor m_executableColour;                  // the class of files with the executable permission, if any
    NodeIndex m_hovered = noNode;
    NodeIndex m_selected = noNode;
    // The zoom animation: the old picture, and the block of the new focus in it
    bool m_zooming = false;
    QPixmap m_zoomFrom;
    QRectF m_zoomStart;
    LayoutSettings m_zoomSettings;
    QElapsedTimer m_zoomClock;
    QTimer m_zoomTimer;
    QHash<NodeIndex, qint64> m_flashUntil;  // changed elements, until when they are drawn lighter
    QElapsedTimer m_flashClock;
    QTimer m_flashTimer;
    qint64 m_lastInteraction = 0;  // when the mouse last moved or pressed, on m_flashClock
    int m_idleFrames = 0;
};
