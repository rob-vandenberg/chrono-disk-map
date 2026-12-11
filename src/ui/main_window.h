#pragma once

#include <QMainWindow>

// --- Version ------------------------------------------------------------
// main_window.h 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Initial release

class QAction;
class QLabel;
class QMdiArea;
class QMenu;

// The main window (SPECIFICATION.md chapter 2): the menu bar, the toolbar of twelve buttons, the view area where the
// views are child windows, and the status bar. It remembers its size, place and maximized state between runs.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    QMdiArea* viewArea() const { return m_viewArea; }
    void setMasterStatus(const QString& status);   // "Ready", "Scanning...", "Filtering..."
    void updateTitle();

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
    QAction* checkForUpdatesAction = nullptr;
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

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void createActions();
    void createMenus();
    void createToolBar();
    void restoreWindowState();

    QMdiArea* m_viewArea = nullptr;
    QLabel* m_statusLabel = nullptr;
    QMenu* m_windowsMenu = nullptr;
};
