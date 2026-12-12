#pragma once

#include "core/file_tree.h"
#include "core/filter_run.h"

#include <QList>
#include <QTimer>
#include <QWidget>

// --- Version ------------------------------------------------------------
// view_window.h 1.0.31

// --- Version history ----------------------------------------------------
// v1.0.31: changeEvent: the danger colour follows a change of theme
// v0.3.24: The detail level stops at the deepest level below the focus
// v0.2.21: A filter from the command line
// v0.2.20: Changed settings reach an open view
// v0.2.17: A removed file leaves the filter's counts on its own
// v0.1.16: The full right-click menu, Rename
// v0.1.15: Keeping the place by its path through a new master scan or a scan of the view
// v0.1.14: The right-click menu, Move to Trash, the colour tags
// v0.1.13: The filter: applying it in portions, its progress, a filter that cannot be read in red
// v0.0.10: The colour style and the free and unknown space of the view
// v0.0.9: Navigation: zoom in, Back, Forward, Upper level, Home; the detail level
// v0.0.8: Initial release

struct AppSettings;
class MapWidget;
class QLabel;
class QMenu;
class StatusProgress;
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
    bool canAddDetail() const;
    void detailMayHaveChanged();
    bool canGoForward() const { return !m_forward.isEmpty(); }
    bool canGoUp() const;
    int detailLevel() const;
    void setFileClassesStyle(bool on);
    void setShowFreeSpace(bool on);
    void setShowUnknownSpace(bool on);

    // The filter (SPECIFICATION.md chapter 8): applies the text of the filter field
    void applyFilter();
    // Edit > Configure changed the settings (14)
    void settingsChanged();
    // Puts a filter in the filter field and applies it (the command line, 15.4.3); false when it cannot be read
    bool applyFilterText(const QString& text);
    QString appliedFilter() const { return m_appliedFilter; }
    const FilterRun& filterRun() const { return m_filterRun; }
    bool isFiltering() const { return m_filterRun.isFiltering(); }

    // The colour tags (SPECIFICATION.md chapter 9): tag or untag the selected element, or the one under the pointer
    void toggleTag(int tag);
    // Every tag in the focus and below
    void removeAllTags();
    // The right-click menu of an element (6.5)
    void showMenu(NodeIndex node, const QPoint& globalPosition);
    // Puts the items of an element's menu into a menu
    void fillMenu(QMenu& menu, NodeIndex node);
    // Asks for a new name, then renames the element on the disk and in the map
    void renameElement(NodeIndex node);
    // Asks, then moves an element to the Trash; it leaves the map when that worked (R-21)
    void moveToTrash(NodeIndex node);

signals:
    // The focus, the history or the detail level changed
    void navigationChanged();
    // Filtering started or ended
    void filteringChanged();

protected:
    // A change of theme: a filter text shown in the danger colour takes the new theme's (P1, the owner, Q52)
    void changeEvent(QEvent* event) override;

private:
    // Focuses a folder; the folder that was left stays selected when it is in view
    void showFocus(NodeIndex focus, bool animate, NodeIndex select);
    void filterSome();
    void elementRemoved(NodeIndex index);
    // After elements left the tree: a focus inside them moves up (and with keepPlace is found again by its path as
    // the scan reads it back), the history and selection forget them, the filter starts again
    // With refilter, a filter counts from the start again; a single removed file is counted on its own instead
    void leaveRemovedElements(bool keepPlace, bool refilterAll = true);
    void aboutToReplaceTree();
    void treeReplaced();
    void findWantedFocus();
    void tagsChanged();
    void refilter();
    void startFilterWork();

private:
    Scanner* m_scanner = nullptr;
    MapWidget* m_map = nullptr;
    QLineEdit* m_filter = nullptr;
    QPushButton* m_filterButton = nullptr;
    StatusProgress* m_status = nullptr;
    const AppSettings& m_settings;
    FilterRun m_filterRun;
    QString m_appliedFilter;
    QTimer m_filterTimer;
    int m_shownPercent = -1;
    QByteArray m_wantedFocus;   // the path of the focus to return to once the scan has read it again
    QTimer m_findTimer;
    QList<NodeIndex> m_back;
    QList<NodeIndex> m_forward;
};
