#pragma once

#include "core/map_layout.h"

#include <QPixmap>
#include <QTimer>
#include <QWidget>

// --- Version ------------------------------------------------------------
// map_widget.h 0.0.8

// --- Version history ----------------------------------------------------
// v0.0.8: Initial release

struct AppSettings;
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
    int detailLevel() const { return m_detailLevel; }
    void setDetailLevel(int level);
    const MapLayout& layout();
    // Draws again from the tree, after the tree or a setting changed
    void refresh();

    static constexpr int barWidth = 6;

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void checkForChanges();
    void renderMap();
    LayoutSettings layoutSettings() const;
    QColor baseColour(NodeIndex node) const;
    QString headerText(NodeIndex node, bool focus) const;
    void drawCentredText(QPainter& painter, const QRectF& rect, NodeIndex node) const;

    const AppSettings& m_settings;
    Scanner* m_scanner = nullptr;
    NodeIndex m_focus = noNode;
    int m_detailLevel = 3;
    MapLayout m_layout;
    bool m_layoutValid = false;
    QPixmap m_picture;
    bool m_pictureValid = false;
    quint64 m_drawnRevision = 0;
    QTimer m_frameTimer;
};
