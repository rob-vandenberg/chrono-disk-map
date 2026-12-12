#include "ui/main_window.h"

#include "core/mount_table.h"
#include "core/root_mode.h"
#include "core/snapshot.h"
#include "ui/log_console.h"
#include "ui/start_dialog.h"
#include "ui/status_progress.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QIcon>
#include <QLabel>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QSettings>
#include <QStatusBar>
#include <QToolBar>
#include <QToolButton>
#include <QUrl>
#include <QWindow>

// --- Version ------------------------------------------------------------
// main_window.cpp 0.3.25

// --- Version history ----------------------------------------------------
// v0.3.25: Every icon is drawn by us, none taken from the desktop's theme
// v0.3.24: The detail level of the active view shows in the status bar; its signs are 24 by 24 pixels
// v0.3.23: A sign in the status bar tells the log holds lines; the title says when it runs as root
// v0.2.19: A snapshot dropped on the window, or started in the start dialog, opens
// v0.2.17: The log console; asking for attention after a hidden scan
// v0.1.15: Tile Horizontally and Tile Vertically; the Windows menu for the list of views
// v0.1.14: The keys of the colour tags
// v0.0.12: The master status with the scan's progress bar
// v0.0.7: The start dialog at New and at the start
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

namespace {
constexpr int statusIconSize = 24;  // every sign in the status bar (the owner, 12 December 2026)
}  // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setAcceptDrops(true);
    m_viewArea = new QMdiArea(this);
    m_viewArea->setBackground(palette().window());  // plain window grey with no view open (2.3)
    setCentralWidget(m_viewArea);
    createActions();
    createMenus();
    createToolBar();
    m_status = new StatusProgress(this);
    statusBar()->addWidget(m_status, 1);
    statusBar()->setSizeGripEnabled(true);
    setMasterStatus(QStringLiteral("Ready"));
    m_logConsole = new LogConsole(this);
    connect(showLogConsoleAction, &QAction::triggered, m_logConsole, [this] {
        m_logConsole->show();
        m_logConsole->raise();
    });
    // The log never jumps up by itself: a sign at the right end of the status bar says it holds lines (15.1)
    m_logSign = new QToolButton(this);
    m_logSign->setObjectName(QStringLiteral("logSign"));
    m_logSign->setAutoRaise(true);
    m_logSign->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_logSign->setIcon(QIcon(QStringLiteral(":/icon-status-warning.svg")));
    m_logSign->setIconSize(QSize(statusIconSize, statusIconSize));
    m_logSign->hide();
    statusBar()->addPermanentWidget(m_logSign);
    // The detail level of the active view, at the very right, where it never moves when the warning sign comes or goes
    m_detailSign = new QToolButton(this);
    m_detailSign->setObjectName(QStringLiteral("detailSign"));
    m_detailSign->setAutoRaise(true);
    m_detailSign->setFocusPolicy(Qt::NoFocus);
    m_detailSign->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_detailSign->setIcon(QIcon(QStringLiteral(":/icon-status-detail.svg")));
    m_detailSign->setIconSize(QSize(statusIconSize, statusIconSize));
    m_detailSign->hide();
    statusBar()->addPermanentWidget(m_detailSign);
    connect(m_logSign, &QToolButton::clicked, showLogConsoleAction, &QAction::trigger);
    connect(m_logConsole, &LogConsole::lineCountChanged, this, [this](int count) {
        m_logSign->setVisible(count > 0);
        m_logSign->setText(QString::number(count));
        m_logSign->setToolTip(count == 1 ? QStringLiteral("1 message in the log console. Click to open.")
                                         : QStringLiteral("%1 messages in the log console. Click to open.").arg(count));
    });
    connect(m_viewArea, &QMdiArea::subWindowActivated, this, &MainWindow::updateTitle);
    updateTitle();
    restoreWindowState();
}

void MainWindow::createActions()
{
    newViewAction = makeAction(this, QStringLiteral("New"), QStringLiteral("toolbar-new-view"),
                               {QKeySequence(Qt::CTRL | Qt::Key_N)}, QStringLiteral("New view (Ctrl+N)"));
    connect(newViewAction, &QAction::triggered, this, &MainWindow::showStartDialog);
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
    connect(tileHorizontallyAction, &QAction::triggered, this, [this] { tileViews(true); });
    connect(tileVerticallyAction, &QAction::triggered, this, [this] { tileViews(false); });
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
    // The tags have keys only, no menu item: Ctrl+1 to Ctrl+4, and 1 to 4 outside the filter field (9.1)
    const char* colours[] = {"red", "yellow", "green", "blue"};
    for (int tag = 0; tag < 4; ++tag) {
        tagActions[tag] = makeAction(this, QStringLiteral("Tag %1").arg(QLatin1String(colours[tag])), QString(),
                                     {QKeySequence(Qt::CTRL | (Qt::Key_1 + tag)), QKeySequence(Qt::Key_1 + tag)});
        addAction(tagActions[tag]);
    }
    removeTagsAction = makeAction(this, QStringLiteral("Remove all tags"), QString(),
                                  {QKeySequence(Qt::CTRL | Qt::Key_0), QKeySequence(Qt::Key_0)});
    addAction(removeTagsAction);
    // Everything but New needs a view (2.2.2, 2.1.6); the views enable them
    for (QAction* action : {exportAction, closeViewAction, tileHorizontallyAction, tileVerticallyAction,
                            cascadeAction, minimizeAllAction, backAction, forwardAction, upperLevelAction,
                            homeAction, masterScanAction, scanViewAction, lessDetailAction, moreDetailAction,
                            fileClassesAction, freeSpaceAction, unknownSpaceAction, tagActions[0], tagActions[1],
                            tagActions[2], tagActions[3], removeTagsAction})
        action->setEnabled(false);
}

void MainWindow::tileViews(bool horizontally)
{
    QList<QMdiSubWindow*> views;
    for (QMdiSubWindow* view : m_viewArea->subWindowList())
        if (!view->isMinimized())
            views.append(view);
    if (views.isEmpty())
        return;
    const QRect area = m_viewArea->viewport()->rect();
    const int count = static_cast<int>(views.size());
    for (int index = 0; index < count; ++index) {
        QMdiSubWindow* view = views[index];
        if (view->isMaximized())
            view->showNormal();
        // Each view a strip of the area, the last one taking what rounding leaves
        QRect strip;
        if (horizontally) {
            const int top = area.height() * index / count;
            strip = QRect(0, top, area.width(), area.height() * (index + 1) / count - top);
        } else {
            const int left = area.width() * index / count;
            strip = QRect(left, 0, area.width() * (index + 1) / count - left, area.height());
        }
        view->setGeometry(strip);
    }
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

void MainWindow::showStartDialog()
{
    if (!m_startDialog) {
        // The partitions are read each time it opens, so a disk plugged in meanwhile is offered
        m_startDialog = new StartDialog(MountTable::readSystem(), this);
        m_startDialog->setAttribute(Qt::WA_DeleteOnClose);
        connect(m_startDialog, &StartDialog::scanRequested, this, &MainWindow::scanRequested);
        connect(m_startDialog, &StartDialog::snapshotRequested, this, &MainWindow::snapshotRequested);
        connect(m_startDialog, &QObject::destroyed, this, [this] { m_startDialog = nullptr; });
    }
    centreStartDialog();
    m_startDialog->show();
    m_startDialog->raise();
    m_startDialog->activateWindow();
}

void MainWindow::setMasterStatus(const QString& status, double progress)
{
    QString text = QStringLiteral("Master status: ") + status;
    if (progress >= 0)
        text += QStringLiteral(" %1%").arg(static_cast<int>(progress * 100));
    m_status->setStatus(text, progress);
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event)
{
    // A snapshot file dropped on the window opens it (13.2)
    const QList<QUrl> urls = event->mimeData()->urls();
    if (!urls.isEmpty() && urls.first().isLocalFile())
        event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* event)
{
    for (const QUrl& url : event->mimeData()->urls()) {
        if (!url.isLocalFile())
            continue;
        QString error;
        if (looksLikeSnapshot(url.toLocalFile(), &error))
            emit snapshotRequested(url.toLocalFile(), nullptr);
        else
            QMessageBox::warning(this, QStringLiteral("Chrono Disk Map"),
                                 QStringLiteral("\"%1\" cannot be opened.\n%2").arg(url.toLocalFile(), error));
    }
    event->acceptProposedAction();
}

void MainWindow::askAttentionIfHidden()
{
    if (isMinimized() || !isActiveWindow())
        QApplication::alert(this);
}

QString MainWindow::masterStatusText() const
{
    return m_status->text();
}

double MainWindow::masterStatusProgress() const
{
    return m_status->progress();
}

void MainWindow::showDetailLevel(int level)
{
    m_detailSign->setVisible(level > 0);
    m_detailSign->setText(QString::number(level));
    m_detailSign->setToolTip(QStringLiteral("Detail level %1 (Ctrl+- / Ctrl++)").arg(level));
}

void MainWindow::updateTitle()
{
    // As root, the title says so at once, so the person always knows which of the two is open
    QString title = (runsAsRoot() ? QStringLiteral("Chrono Disk Map (root) ") : QStringLiteral("Chrono Disk Map "))
                    + QApplication::applicationVersion();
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

void MainWindow::centreStartDialog()
{
    if (!m_startDialog)
        return;
    const QPoint middle = m_viewArea->mapToGlobal(m_viewArea->rect().center());
    m_startDialog->move(middle - QPoint(m_startDialog->width() / 2, m_startDialog->height() / 2));
}

void MainWindow::moveEvent(QMoveEvent* event)
{
    QMainWindow::moveEvent(event);
    // The dialog floats in the middle of the view area (chapter 3), also once the window manager placed the window
    centreStartDialog();
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    centreStartDialog();
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    // The window is first exposed once the window manager placed it on screen (whether or not it activates it), so
    // its middle is known
    if (m_startDialogPending && watched == windowHandle() && event->type() == QEvent::Expose
        && windowHandle()->isExposed()) {
        m_startDialogPending = false;
        QMetaObject::invokeMethod(this, &MainWindow::showStartDialog, Qt::QueuedConnection);
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::showStartDialogWhenPlaced()
{
    m_startDialogPending = true;
    if (QWindow* handle = windowHandle())
        handle->installEventFilter(this);
    else
        showStartDialog();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    QSettings store;
    store.setValue(QStringLiteral("MainWindow/geometry"), saveGeometry());
    event->accept();
}
