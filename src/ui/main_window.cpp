#include "ui/main_window.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QIcon>
#include <QLabel>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QMenuBar>
#include <QSettings>
#include <QStatusBar>
#include <QToolBar>

// --- Version ------------------------------------------------------------
// main_window.cpp 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Initial release

namespace {

QAction* makeAction(QObject* owner, const QString& text, const QString& icon = QString(),
                    const QList<QKeySequence>& keys = {}, const QString& toolTip = QString())
{
    auto* action = new QAction(text, owner);
    if (!icon.isEmpty())
        action->setIcon(QIcon(QStringLiteral(":/") + icon + QStringLiteral(".svg")));
    if (!keys.isEmpty())
        action->setShortcuts(keys);
    if (!toolTip.isEmpty())
        action->setToolTip(toolTip);
    return action;
}

}  // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    m_viewArea = new QMdiArea(this);
    m_viewArea->setBackground(palette().window());  // plain window grey with no view open (2.3)
    setCentralWidget(m_viewArea);
    createActions();
    createMenus();
    createToolBar();
    m_statusLabel = new QLabel(this);
    statusBar()->addWidget(m_statusLabel, 1);
    statusBar()->setSizeGripEnabled(true);
    setMasterStatus(QStringLiteral("Ready"));
    connect(m_viewArea, &QMdiArea::subWindowActivated, this, &MainWindow::updateTitle);
    updateTitle();
    restoreWindowState();
}

void MainWindow::createActions()
{
    newViewAction = makeAction(this, QStringLiteral("New"), QStringLiteral("toolbar-new-view"),
                               {QKeySequence(Qt::CTRL | Qt::Key_N)}, QStringLiteral("New view (Ctrl+N)"));
    exportAction = makeAction(this, QStringLiteral("Export to file"));
    exitAction = makeAction(this, QStringLiteral("Exit"));
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
    configureAction = makeAction(this, QStringLiteral("Configure"));
    showLogConsoleAction = makeAction(this, QStringLiteral("Show Log Console"));
    tileHorizontallyAction = makeAction(this, QStringLiteral("Tile Horizontally"));
    tileVerticallyAction = makeAction(this, QStringLiteral("Tile Vertically"));
    cascadeAction = makeAction(this, QStringLiteral("Cascade"));
    minimizeAllAction = makeAction(this, QStringLiteral("Minimize All"));
    closeViewAction = makeAction(this, QStringLiteral("Close"));
    connect(cascadeAction, &QAction::triggered, m_viewArea, &QMdiArea::cascadeSubWindows);
    connect(closeViewAction, &QAction::triggered, m_viewArea, &QMdiArea::closeActiveSubWindow);
    connect(minimizeAllAction, &QAction::triggered, this, [this] {
        for (QMdiSubWindow* view : m_viewArea->subWindowList())
            view->showMinimized();
    });
    // Help: no function yet (REQUIREMENTS.md R-18)
    supportWebsiteAction = makeAction(this, QStringLiteral("Support website"));
    checkForUpdatesAction = makeAction(this, QStringLiteral("Check for updates"));
    aboutAction = makeAction(this, QStringLiteral("About"));

    backAction = makeAction(this, QStringLiteral("Go back"), QStringLiteral("toolbar-back"),
                            {QKeySequence(Qt::Key_Backspace)}, QStringLiteral("Go back (Backspace)"));
    forwardAction = makeAction(this, QStringLiteral("Go forward"), QStringLiteral("toolbar-forward"),
                               {QKeySequence(Qt::SHIFT | Qt::Key_Backspace)},
                               QStringLiteral("Go forward (Shift+Backspace)"));
    upperLevelAction = makeAction(this, QStringLiteral("Upper level"), QStringLiteral("toolbar-upper-level"),
                                  {QKeySequence(Qt::CTRL | Qt::Key_Up)}, QStringLiteral("Upper level (Ctrl+Up)"));
    homeAction = makeAction(this, QStringLiteral("Home"), QStringLiteral("toolbar-home"),
                            {QKeySequence(Qt::CTRL | Qt::Key_Home)}, QStringLiteral("Home (Ctrl+Home)"));
    masterScanAction = makeAction(this, QStringLiteral("Perform a new master scan"),
                                  QStringLiteral("toolbar-master-scan"), {},
                                  QStringLiteral("Perform a new master scan"));
    scanViewAction = makeAction(this, QStringLiteral("Scan entire view using master scan"),
                                QStringLiteral("toolbar-scan-view"), {},
                                QStringLiteral("Scan entire view using master scan"));
    lessDetailAction = makeAction(this, QStringLiteral("Less detail"), QStringLiteral("toolbar-less-detail"),
                                  {QKeySequence(Qt::CTRL | Qt::Key_Minus)}, QStringLiteral("Less detail (Ctrl -)"));
    moreDetailAction = makeAction(this, QStringLiteral("More detail"), QStringLiteral("toolbar-more-detail"),
                                  {QKeySequence(Qt::CTRL | Qt::Key_Plus), QKeySequence(Qt::CTRL | Qt::Key_Equal)},
                                  QStringLiteral("More detail (Ctrl +)"));
    fileClassesAction = makeAction(this, QStringLiteral("File Classes style"), QStringLiteral("toolbar-file-classes"),
                                   {QKeySequence(Qt::CTRL | Qt::Key_T)},
                                   QStringLiteral("File Classes style (Ctrl+T)"));
    freeSpaceAction = makeAction(this, QStringLiteral("Show free space"), QStringLiteral("toolbar-free-space"),
                                 {QKeySequence(Qt::CTRL | Qt::Key_F)}, QStringLiteral("Show free space (Ctrl+F)"));
    unknownSpaceAction = makeAction(this, QStringLiteral("Show unaccessible space"),
                                    QStringLiteral("toolbar-unknown-space"), {QKeySequence(Qt::CTRL | Qt::Key_U)},
                                    QStringLiteral("Show unaccessible (or not yet scanned) space (Ctrl+U)"));
    for (QAction* toggle : {fileClassesAction, freeSpaceAction, unknownSpaceAction})
        toggle->setCheckable(true);
    // Everything but New needs a view (2.2.2, 2.1.6); the views enable them
    for (QAction* action : {exportAction, closeViewAction, tileHorizontallyAction, tileVerticallyAction,
                            cascadeAction, minimizeAllAction, backAction, forwardAction, upperLevelAction,
                            homeAction, masterScanAction, scanViewAction, lessDetailAction, moreDetailAction,
                            fileClassesAction, freeSpaceAction, unknownSpaceAction})
        action->setEnabled(false);
}

void MainWindow::createMenus()
{
    QMenu* file = menuBar()->addMenu(QStringLiteral("File"));
    file->addAction(newViewAction);
    file->addSeparator();
    file->addAction(exportAction);
    file->addSeparator();
    file->addAction(exitAction);
    QMenu* edit = menuBar()->addMenu(QStringLiteral("Edit"));
    edit->addAction(configureAction);
    m_windowsMenu = menuBar()->addMenu(QStringLiteral("Windows"));
    m_windowsMenu->addAction(showLogConsoleAction);
    m_windowsMenu->addSeparator();
    m_windowsMenu->addActions({tileHorizontallyAction, tileVerticallyAction, cascadeAction, minimizeAllAction,
                               closeViewAction});
    QMenu* help = menuBar()->addMenu(QStringLiteral("Help"));
    help->addActions({supportWebsiteAction, checkForUpdatesAction, aboutAction});
}

void MainWindow::createToolBar()
{
    QToolBar* bar = addToolBar(QStringLiteral("Toolbar"));
    bar->setObjectName(QStringLiteral("toolbar"));
    bar->setIconSize(QSize(32, 32));
    bar->setMovable(false);
    bar->setFloatable(false);
    bar->setContextMenuPolicy(Qt::PreventContextMenu);
    bar->addAction(newViewAction);
    bar->addSeparator();
    bar->addActions({backAction, forwardAction, upperLevelAction, homeAction});
    bar->addSeparator();
    bar->addActions({masterScanAction, scanViewAction});
    bar->addSeparator();
    bar->addActions({lessDetailAction, moreDetailAction});
    bar->addSeparator();
    bar->addActions({fileClassesAction, freeSpaceAction, unknownSpaceAction});
}

void MainWindow::setMasterStatus(const QString& status)
{
    m_statusLabel->setText(QStringLiteral("Master status: ") + status);
}

void MainWindow::updateTitle()
{
    QString title = QStringLiteral("Chrono Disk Map ") + QApplication::applicationVersion();
    QMdiSubWindow* view = m_viewArea->activeSubWindow();
    if (view && view->isMaximized())
        title += QStringLiteral(" - [") + view->windowTitle() + QStringLiteral("]");
    setWindowTitle(title);
}

void MainWindow::restoreWindowState()
{
    QSettings store;
    if (!restoreGeometry(store.value(QStringLiteral("MainWindow/geometry")).toByteArray()))
        resize(1280, 646);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    QSettings store;
    store.setValue(QStringLiteral("MainWindow/geometry"), saveGeometry());
    event->accept();
}
