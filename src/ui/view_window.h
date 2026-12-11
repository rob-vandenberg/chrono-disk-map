#pragma once

#include "core/file_tree.h"

#include <QList>
#include <QWidget>

// --- Version ------------------------------------------------------------
// view_window.h 0.0.10

// --- Version history ----------------------------------------------------
// v0.0.10: The colour style and the free and unknown space of the view
// v0.0.9: Navigation: zoom in, Back, Forward, Upper level, Home; the detail level
// v0.0.8: Initial release

struct AppSettings;
class MapWidget;
class QLabel;
class QLineEdit;
class QPushButton;
class Scanner;

// One view (SPECIFICATION.md 5.1, chapter 12): the filter row and the map of one focus of a master scan. Its title is
// "<path> - full scan..." while the scan runs and "<path> - Ready" after.
class ViewWindow : public QWidget
{
    Q_OBJECT

public:
    ViewWindow(const AppSettings& settings, Scanner* scanner, NodeIndex focus, QWidget* parent = nullptr);

    Scanner* scanner() const { return m_scanner; }
    MapWidget* map() const { return m_map; }
    QString statusText() const;
    // Shows the scan's state in the title and the filter row's status
    void updateState();

    // Navigation (SPECIFICATION.md chapter 6) and the detail level (chapter 7)
    void zoomInto(NodeIndex folder);
    void goBack();
    void goForward();
    void goUp();
    void goHome();
    void lessDetail();
    void moreDetail();
    bool canGoBack() const { return !m_back.isEmpty(); }
    bool canGoForward() const { return !m_forward.isEmpty(); }
    bool canGoUp() const;
    int detailLevel() const;
    void setFileClassesStyle(bool on);
    void setShowFreeSpace(bool on);
    void setShowUnknownSpace(bool on);

signals:
    // The focus, the history or the detail level changed
    void navigationChanged();

private:
    // Focuses a folder; the folder that was left stays selected when it is in view
    void showFocus(NodeIndex focus, bool animate, NodeIndex select);

private:
    Scanner* m_scanner = nullptr;
    MapWidget* m_map = nullptr;
    QLineEdit* m_filter = nullptr;
    QPushButton* m_filterButton = nullptr;
    QLabel* m_status = nullptr;
    QList<NodeIndex> m_back;
    QList<NodeIndex> m_forward;
};
