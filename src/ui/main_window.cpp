#include "ui/main_window.h"
#include "ui/keyboard_shortcuts.h"
#include "ui/settings/program_scale.h"
#include "ui/settings/scaled_sizes.h"

#include "core/mount_table.h"
#include "core/root_mode.h"
#include "core/snapshot.h"
#include "ui/log_console.h"
#include "ui/start_dialog.h"
#include "ui/status_progress.h"
#include "ui/language_switch.h"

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
#include "ui/c_message_box.h"
#include <QMimeData>
#include <QSettings>
#include <QStatusBar>
#include <QToolBar>
#include <QToolButton>
#include <QUrl>
#include <QWindow>

// --- Version ------------------------------------------------------------
// main_window.cpp 1.0.45

// --- Version history ----------------------------------------------------
// v1.0.45: The tips write a key that ends in "-" or "+" after a space: "Less detail (Ctrl -)"
// v1.0.43: Every action registered for Settings > Keyboard shortcuts, with the keys kept in the settings (19);
//          the toolbar tips and the detail sign name the keys the actions have now
// v1.0.42: The start dialog centred again once it shows at its kept size
// v1.0.40: CMessageBox in place of QMessageBox (application-requirements.md 2.1)
// v1.0.34: F1 opens About; Help > Check for updates removed (Q60)
// v1.0.31: Edit > Preferences...
// v1.0.30: Every size at 100%, scaled with the UI scaling (application-requirements.md 10)
// v1.0.29: Every text through tr(), set again on a change of language; the log count with a plural form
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

// An action without words: setTexts gives it its text and tooltip, in the language in use
QAction* makeAction(QObject* owner, const QString& icon = QString(), const QList<QKeySequence>& keys = {})
{
    auto* action = new QAction(owner);
    if (!icon.isEmpty())
        action->setIcon(QIcon(QStringLiteral(":/") + icon + QStringLiteral(".svg")));
    if (!keys.isEmpty())
        action->setShortcuts(keys);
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
    setMasterStatus(tr("Ready"));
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
    chrono_disk_map::setScaledIconSize(m_logSign, statusIconSize);
    m_logSign->hide();
    statusBar()->addPermanentWidget(m_logSign);
    // The detail level of the active view, at the very right, where it never moves when the warning sign comes or goes
    m_detailSign = new QToolButton(this);
    m_detailSign->setObjectName(QStringLiteral("detailSign"));
    m_detailSign->setAutoRaise(true);
    m_detailSign->setFocusPolicy(Qt::NoFocus);
    m_detailSign->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_detailSign->setIcon(QIcon(QStringLiteral(":/icon-status-detail.svg")));
    chrono_disk_map::setScaledIconSize(m_detailSign, statusIconSize);
    m_detailSign->hide();
    statusBar()->addPermanentWidget(m_detailSign);
    connect(m_logSign, &QToolButton::clicked, showLogConsoleAction, &QAction::trigger);
    connect(m_logConsole, &LogConsole::lineCountChanged, this, &MainWindow::showLogCount);
    connect(m_viewArea, &QMdiArea::subWindowActivated, this, &MainWindow::updateTitle);
    chrono_disk_map::showTranslated(this, [this] { setTexts(); });
    restoreWindowState();
}

void MainWindow::createActions()
{
    newViewAction = makeAction(this, QStringLiteral("toolbar-new-view"), {QKeySequence(Qt::CTRL | Qt::Key_N)});
    connect(newViewAction, &QAction::triggered, this, &MainWindow::showStartDialog);
    exportAction = makeAction(this);
    exitAction = makeAction(this);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
    configureAction = makeAction(this);
    showLogConsoleAction = makeAction(this);
    tileHorizontallyAction = makeAction(this);
    tileVerticallyAction = makeAction(this);
    cascadeAction = makeAction(this);
    minimizeAllAction = makeAction(this);
    closeViewAction = makeAction(this);
    connect(cascadeAction, &QAction::triggered, m_viewArea, &QMdiArea::cascadeSubWindows);
    connect(tileHorizontallyAction, &QAction::triggered, this, [this] { tileViews(true); });
    connect(tileVerticallyAction, &QAction::triggered, this, [this] { tileViews(false); });
    connect(closeViewAction, &QAction::triggered, m_viewArea, &QMdiArea::closeActiveSubWindow);
    connect(minimizeAllAction, &QAction::triggered, this, [this] {
        for (QMdiSubWindow* view : m_viewArea->subWindowList())
            view->showMinimized();
    });
    // Help: Support website has no function yet (REQUIREMENTS.md R-18); About and F1 open the About window (16)
    supportWebsiteAction = makeAction(this);
    aboutAction = makeAction(this, QString(), {QKeySequence(Qt::Key_F1)});

    backAction = makeAction(this, QStringLiteral("toolbar-back"), {QKeySequence(Qt::Key_Backspace)});
    forwardAction = makeAction(this, QStringLiteral("toolbar-forward"), {QKeySequence(Qt::SHIFT | Qt::Key_Backspace)});
    upperLevelAction = makeAction(this, QStringLiteral("toolbar-upper-level"), {QKeySequence(Qt::CTRL | Qt::Key_Up)});
    homeAction = makeAction(this, QStringLiteral("toolbar-home"), {QKeySequence(Qt::CTRL | Qt::Key_Home)});
    masterScanAction = makeAction(this, QStringLiteral("toolbar-master-scan"));
    scanViewAction = makeAction(this, QStringLiteral("toolbar-scan-view"));
    lessDetailAction = makeAction(this, QStringLiteral("toolbar-less-detail"), {QKeySequence(Qt::CTRL | Qt::Key_Minus)});
    moreDetailAction = makeAction(this, QStringLiteral("toolbar-more-detail"),
                                  {QKeySequence(Qt::CTRL | Qt::Key_Plus), QKeySequence(Qt::CTRL | Qt::Key_Equal)});
    fileClassesAction = makeAction(this, QStringLiteral("toolbar-file-classes"), {QKeySequence(Qt::CTRL | Qt::Key_T)});
    freeSpaceAction = makeAction(this, QStringLiteral("toolbar-free-space"), {QKeySequence(Qt::CTRL | Qt::Key_F)});
    unknownSpaceAction = makeAction(this, QStringLiteral("toolbar-unknown-space"), {QKeySequence(Qt::CTRL | Qt::Key_U)});
    for (QAction* toggle : {fileClassesAction, freeSpaceAction, unknownSpaceAction})
        toggle->setCheckable(true);
    // The tags have keys only, no menu item: Ctrl+1 to Ctrl+4, and 1 to 4 outside the filter field (9.1)
    for (int tag = 0; tag < 4; ++tag) {
        tagActions[tag] = makeAction(this, QString(),
                                     {QKeySequence(Qt::CTRL | (Qt::Key_1 + tag)), QKeySequence(Qt::Key_1 + tag)});
        addAction(tagActions[tag]);
    }
    removeTagsAction = makeAction(this, QString(),
                                  {QKeySequence(Qt::CTRL | Qt::Key_0), QKeySequence(Qt::Key_0)});
    addAction(removeTagsAction);
    // Everything but New needs a view (2.2.2, 2.1.6); the views enable them
    for (QAction* action : {exportAction, closeViewAction, tileHorizontallyAction, tileVerticallyAction,
                            cascadeAction, minimizeAllAction, backAction, forwardAction, upperLevelAction,
                            homeAction, masterScanAction, scanViewAction, lessDetailAction, moreDetailAction,
                            fileClassesAction, freeSpaceAction, unknownSpaceAction, tagActions[0], tagActions[1],
                            tagActions[2], tagActions[3], removeTagsAction})
        action->setEnabled(false);
    // Every action can have a key (application-requirements.md 19.1), in the order of the menus, then the toolbar,
    // then the tags; the keys they have here are their standard keys, the person's own are kept in the settings
    m_keyboardShortcuts = new chrono_disk_map::KeyboardShortcuts(this);
    const QList<std::pair<const char*, QAction*>> all = {
        {"new", newViewAction}, {"export", exportAction}, {"exit", exitAction}, {"preferences", configureAction},
        {"show-log-console", showLogConsoleAction}, {"tile-horizontally", tileHorizontallyAction},
        {"tile-vertically", tileVerticallyAction}, {"cascade", cascadeAction}, {"minimize-all", minimizeAllAction},
        {"close-view", closeViewAction}, {"support-website", supportWebsiteAction}, {"about", aboutAction},
        {"go-back", backAction}, {"go-forward", forwardAction}, {"upper-level", upperLevelAction},
        {"home", homeAction}, {"master-scan", masterScanAction}, {"scan-view", scanViewAction},
        {"less-detail", lessDetailAction}, {"more-detail", moreDetailAction}, {"file-classes", fileClassesAction},
        {"free-space", freeSpaceAction}, {"unknown-space", unknownSpaceAction}, {"tag-red", tagActions[0]},
        {"tag-yellow", tagActions[1]}, {"tag-green", tagActions[2]}, {"tag-blue", tagActions[3]},
        {"remove-tags", removeTagsAction}};
    for (const auto& [id, action] : all)
        m_keyboardShortcuts->add(QString::fromLatin1(id), action);
    m_keyboardShortcuts->load();
    for (QAction* action : {newViewAction, backAction, forwardAction, upperLevelAction, homeAction, lessDetailAction,
                            moreDetailAction, fileClassesAction, freeSpaceAction, unknownSpaceAction})
        connect(action, &QAction::changed, this, &MainWindow::showKeysInTips);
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
    m_fileMenu = menuBar()->addMenu(QString());
    m_fileMenu->addAction(newViewAction);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(exportAction);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(exitAction);
    m_editMenu = menuBar()->addMenu(QString());
    m_editMenu->addAction(configureAction);
    m_windowsMenu = menuBar()->addMenu(QString());
    m_windowsMenu->addAction(showLogConsoleAction);
    m_windowsMenu->addSeparator();
    m_windowsMenu->addActions({tileHorizontallyAction, tileVerticallyAction, cascadeAction, minimizeAllAction,
                               closeViewAction});
    m_helpMenu = menuBar()->addMenu(QString());
    // The About window's Check for Update took the place of Help > Check for updates (the owner, Q60)
    m_helpMenu->addActions({supportWebsiteAction, aboutAction});
}

void MainWindow::setTexts()
{
    m_fileMenu->setTitle(tr("File"));
    m_editMenu->setTitle(tr("Edit"));
    m_windowsMenu->setTitle(tr("Windows"));
    m_helpMenu->setTitle(tr("Help"));
    m_toolBar->setWindowTitle(tr("Toolbar"));
    newViewAction->setText(tr("New"));
    m_tips[newViewAction] = tr("New view");
    exportAction->setText(tr("Export to file"));
    exitAction->setText(tr("Exit"));
    configureAction->setText(tr("Preferences..."));
    showLogConsoleAction->setText(tr("Show Log Console"));
    tileHorizontallyAction->setText(tr("Tile Horizontally"));
    tileVerticallyAction->setText(tr("Tile Vertically"));
    cascadeAction->setText(tr("Cascade"));
    minimizeAllAction->setText(tr("Minimize All"));
    closeViewAction->setText(tr("Close"));
    supportWebsiteAction->setText(tr("Support website"));
    aboutAction->setText(tr("About"));
    backAction->setText(tr("Go back"));
    m_tips[backAction] = tr("Go back");
    forwardAction->setText(tr("Go forward"));
    m_tips[forwardAction] = tr("Go forward");
    upperLevelAction->setText(tr("Upper level"));
    m_tips[upperLevelAction] = tr("Upper level");
    homeAction->setText(tr("Home"));
    m_tips[homeAction] = tr("Home");
    masterScanAction->setText(tr("Perform a new master scan"));
    masterScanAction->setToolTip(tr("Perform a new master scan"));
    scanViewAction->setText(tr("Scan entire view using master scan"));
    scanViewAction->setToolTip(tr("Scan entire view using master scan"));
    lessDetailAction->setText(tr("Less detail"));
    m_tips[lessDetailAction] = tr("Less detail");
    moreDetailAction->setText(tr("More detail"));
    m_tips[moreDetailAction] = tr("More detail");
    fileClassesAction->setText(tr("File Classes style"));
    m_tips[fileClassesAction] = tr("File Classes style");
    freeSpaceAction->setText(tr("Show free space"));
    m_tips[freeSpaceAction] = tr("Show free space");
    unknownSpaceAction->setText(tr("Show unaccessible space"));
    m_tips[unknownSpaceAction] = tr("Show unaccessible (or not yet scanned) space");
    tagActions[0]->setText(tr("Tag red"));
    tagActions[1]->setText(tr("Tag yellow"));
    tagActions[2]->setText(tr("Tag green"));
    tagActions[3]->setText(tr("Tag blue"));
    removeTagsAction->setText(tr("Remove all tags"));
    showKeysInTips();
    showLogCount(m_logCount);
    if (m_detailLevel > 0)
        showDetailLevel(m_detailLevel);
    updateTitle();
}

void MainWindow::showLogCount(int count)
{
    m_logCount = count;
    m_logSign->setVisible(count > 0);
    m_logSign->setText(QString::number(count));
    m_logSign->setToolTip(tr("%n message(s) in the log console. Click to open.", nullptr, count));
}

void MainWindow::createToolBar()
{
    QToolBar* bar = addToolBar(QString());
    m_toolBar = bar;
    bar->setObjectName(QStringLiteral("toolbar"));
    chrono_disk_map::setScaledIconSize(bar, 32);  // 32 px at 100% (the owner, Q47), drawn again sharp at every scale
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
    // Again at the size it was given back as it showed (its kept size, application-requirements.md 2.3)
    centreStartDialog();
    m_startDialog->raise();
    m_startDialog->activateWindow();
}

void MainWindow::setMasterStatus(const QString& status, double progress)
{
    // The word of the state comes translated from the caller; the share is written after it, as "Scanning... 45%"
    QString text = tr("Master status: %1").arg(status);
    if (progress >= 0)
        text = tr("Master status: %1 %2%").arg(status).arg(static_cast<int>(progress * 100));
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
            CMessageBox::warning(this, QStringLiteral("Chrono Disk Map"),
                                 tr("\"%1\" cannot be opened.\n%2").arg(url.toLocalFile(), error));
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
    m_detailLevel = level;
    m_detailSign->setVisible(level > 0);
    m_detailSign->setText(QString::number(level));
    // The keys as Less detail and More detail have them now (Settings > Keyboard shortcuts)
    QStringList keys;
    for (const QAction* action : {lessDetailAction, moreDetailAction})
        if (!action->shortcut().isEmpty())
            keys << action->shortcut().toString(QKeySequence::NativeText);
    const QString tip = tr("Detail level %1").arg(level);
    m_detailSign->setToolTip(keys.isEmpty() ? tip : tip + QStringLiteral(" (") + keys.join(QStringLiteral(" / ")) + u')');
}

void MainWindow::showKeysInTips()
{
    // Each tip names the key its action has now, the first as in the menu, and none without a key; again whenever a
    // key changes in Settings > Keyboard shortcuts. A tip that stays the same changes nothing, so this ends there.
    // A key that ends in "-" or "+" stands after a space, not after a "+": "Less detail (Ctrl -)" (the owner)
    for (auto tip = m_tips.cbegin(); tip != m_tips.cend(); ++tip) {
        const QKeySequence key = tip.key()->shortcut();
        QString keyText = key.toString(QKeySequence::NativeText);
        if (keyText.size() > 2 && (keyText.endsWith(QStringLiteral("+-")) || keyText.endsWith(QStringLiteral("++"))))
            keyText = keyText.left(keyText.size() - 2) + u' ' + keyText.back();
        tip.key()->setToolTip(key.isEmpty() ? tip.value() : tip.value() + QStringLiteral(" (") + keyText + u')');
    }
    if (m_detailLevel > 0)
        showDetailLevel(m_detailLevel);
}

void MainWindow::updateTitle()
{
    // As root, the title says so at once, so the person always knows which of the two is open
    // The program's name stays as it is in every language; only "(root)" is a word
    QString title = runsAsRoot() ? tr("Chrono Disk Map (root) %1").arg(QApplication::applicationVersion())
                                 : QStringLiteral("Chrono Disk Map %1").arg(QApplication::applicationVersion());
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
