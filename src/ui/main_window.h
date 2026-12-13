#pragma once

#include <QHash>
#include <QMainWindow>

// --- Version ------------------------------------------------------------
// main_window.h 1.0.43

// --- Version history ----------------------------------------------------
// v1.0.43: keyboardShortcuts()
// v1.0.34: Help > Check for updates removed (Q60)
// v1.0.29: setTexts: every text set again on a change of language
// v0.3.24: The detail level of the active view shows in the status bar
// v0.3.23: A sign in the status bar tells the log holds lines; the title says when it runs as root
// v0.2.19: A snapshot dropped on the window, or started in the start dialog, opens
// v0.2.17: The log console; asking for attention after a hidden scan
// v0.1.15: Tile Horizontally and Tile Vertically; the Windows menu for the list of views
// v0.1.14: The keys of the colour tags
// v0.0.12: The master status with the scan's progress bar
// v0.0.7: The start dialog at New and at the start
// v0.0.6: Initial release

class QAction;
class QLabel;
class LogConsole;
class QToolButton;
class StatusProgress;
class QMdiArea;
class QMenu;
class QToolBar;
class StartDialog;
namespace chrono_disk_map {
class KeyboardShortcuts;
}

// The main window (SPECIFICATION.md chapter 2): the menu bar, the toolbar of twelve buttons, the view area where the
// views are child windows, and the status bar. It remembers its size, place and maximized state between runs.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    QMdiArea* viewArea() const { return m_viewArea; }
    // Every action that can have a key, for Settings > Keyboard shortcuts (application-requirements.md 19)
    chrono_disk_map::KeyboardShortcuts* keyboardShortcuts() const { return m_keyboardShortcuts; }
    // "Ready", "Scanning...", "Filtering..."; progress 0 to 1 adds the percentage and fills the bar, below 0 none
    void setMasterStatus(const QString& status, double progress = -1);
    QString masterStatusText() const;
    double masterStatusProgress() const;
    void updateTitle();
    // The start dialog "Choose your Space", floating in the middle of the view area (SPECIFICATION.md chapter 3)
    void showStartDialog();
    // Opens the start dialog once the window is on screen, where the window manager placed it
    void showStartDialogWhenPlaced();  // call after show()

signals:
    void scanRequested(const QString& path);
    void snapshotRequested(const QString& file, bool* opened);

public:

    // The actions, for the views to connect to and enable
    QAction* newViewAction = nullptr;
    QAction* exportAction = nullptr;
    QAction* exitAction = nullptr;
    QAction* configureAction = nullptr;
    QAction* showLogConsoleAction = nullptr;
    QAction* tileHorizontallyAction = nullptr;
    QAction* tileVerticallyAction = nullptr;
    QAction* cascadeAction = nullptr;
    QAction* minimizeAllAction = nullptr;
    QAction* closeViewAction = nullptr;
    QAction* supportWebsiteAction = nullptr;
    QAction* aboutAction = nullptr;
    QAction* backAction = nullptr;
    QAction* forwardAction = nullptr;
    QAction* upperLevelAction = nullptr;
    QAction* homeAction = nullptr;
    QAction* masterScanAction = nullptr;
    QAction* scanViewAction = nullptr;
    QAction* lessDetailAction = nullptr;
    QAction* moreDetailAction = nullptr;
    QAction* fileClassesAction = nullptr;
    QAction* freeSpaceAction = nullptr;
    QAction* unknownSpaceAction = nullptr;
    // The colour tags (SPECIFICATION.md chapter 9): red, yellow, green, blue, and removing every tag in the view
    QAction* tagActions[4] = {};
    QMenu* windowsMenu() const { return m_windowsMenu; }
    // Tile Horizontally: the views one above the other, each the full width; Tile Vertically: side by side (12.3)
    void tileViews(bool horizontally);
    QAction* removeTagsAction = nullptr;
    LogConsole* logConsole() const { return m_logConsole; }
    // The active view's detail level at the right end of the status bar; 0 hides it (no view open)
    void showDetailLevel(int level);
    // After a scan: the taskbar flashes when the window is minimized or behind other windows (4.8)
    void askAttentionIfHidden();

protected:
    void closeEvent(QCloseEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void createActions();
    void createMenus();
    void createToolBar();
    // Every text of the window, set again in the new language when the language changes (application-requirements.md 8.4)
    void setTexts();
    // The toolbar tips with the keys their actions have now
    void showKeysInTips();
    void showLogCount(int count);
    void restoreWindowState();
    void centreStartDialog();

    QMdiArea* m_viewArea = nullptr;
    chrono_disk_map::KeyboardShortcuts* m_keyboardShortcuts = nullptr;
    StatusProgress* m_status = nullptr;
    LogConsole* m_logConsole = nullptr;
    QToolButton* m_logSign = nullptr;  // the warning sign with the number of log lines (15.1)
    QToolButton* m_detailSign = nullptr;  // a magnifying glass with the detail level
    QMenu* m_fileMenu = nullptr;
    QMenu* m_editMenu = nullptr;
    QMenu* m_windowsMenu = nullptr;
    QMenu* m_helpMenu = nullptr;
    QToolBar* m_toolBar = nullptr;
    int m_logCount = 0;
    int m_detailLevel = 0;
    // The toolbar tips without their keys, in the language in use
    QHash<QAction*, QString> m_tips;
    StartDialog* m_startDialog = nullptr;
    bool m_startDialogPending = false;
};
