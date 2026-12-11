#include "ui/view_manager.h"

#include "core/mount_table.h"
#include "core/scanner.h"
#include "ui/main_window.h"
#include "ui/map_widget.h"
#include "ui/view_window.h"

#include <QAction>
#include <QDir>
#include <QFile>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QMessageBox>

// --- Version ------------------------------------------------------------
// view_manager.cpp 0.1.14

// --- Version history ----------------------------------------------------
// v0.1.14: The keys of the colour tags
// v0.1.13: "Filtering..." while a view filters
// v0.0.12: The scans' combined progress in the master status
// v0.0.10: File Classes style, Show free space, Show unaccessible space act on the active view
// v0.0.9: Back, Forward, Upper level, Home, Less and More detail act on the active view
// v0.0.8: Initial release

ViewManager::ViewManager(MainWindow* window, const AppSettings& settings)
    : m_window(window), m_settings(settings)
{
    connect(window, &MainWindow::scanRequested, this, [this](const QString& path) { openView(path); });
    connect(window->viewArea(), &QMdiArea::subWindowActivated, this, &ViewManager::updateActions);
    m_statusTimer.setInterval(250);
    connect(&m_statusTimer, &QTimer::timeout, this, &ViewManager::updateMasterStatus);
    // The toolbar and the keys act on the active view (SPECIFICATION.md chapter 17)
    const std::pair<QAction*, void (ViewWindow::*)()> commands[] = {
        {window->backAction, &ViewWindow::goBack},        {window->forwardAction, &ViewWindow::goForward},
        {window->upperLevelAction, &ViewWindow::goUp},    {window->homeAction, &ViewWindow::goHome},
        {window->lessDetailAction, &ViewWindow::lessDetail}, {window->moreDetailAction, &ViewWindow::moreDetail}};
    for (int tag = 0; tag < 4; ++tag) {
        connect(window->tagActions[tag], &QAction::triggered, this, [this, tag] {
            if (ViewWindow* view = activeView())
                view->toggleTag(tag + 1);
        });
    }
    connect(window->removeTagsAction, &QAction::triggered, this, [this] {
        if (ViewWindow* view = activeView())
            view->removeAllTags();
    });
    const std::pair<QAction*, void (ViewWindow::*)(bool)> toggles[] = {
        {window->fileClassesAction, &ViewWindow::setFileClassesStyle},
        {window->freeSpaceAction, &ViewWindow::setShowFreeSpace},
        {window->unknownSpaceAction, &ViewWindow::setShowUnknownSpace}};
    for (const auto& [action, toggle] : toggles) {
        connect(action, &QAction::triggered, this, [this, toggle = toggle](bool on) {
            if (ViewWindow* view = activeView())
                (view->*toggle)(on);
        });
    }
    for (const auto& [action, command] : commands) {
        connect(action, &QAction::triggered, this, [this, command = command] {
            if (ViewWindow* view = activeView())
                (view->*command)();
        });
    }
}

ViewManager::~ViewManager()
{
    // The views go before their scans
    for (QMdiSubWindow* view : m_window->viewArea()->subWindowList())
        delete view;
}

NodeIndex ViewManager::findFocus(const Scanner& scanner, const QByteArray& path) const
{
    const QByteArray start = scanner.startPlace();
    if (path == start)
        return scanner.tree()->root();
    const QByteArray prefix = start.endsWith('/') ? start : start + '/';
    if (!path.startsWith(prefix))
        return noNode;
    // Walk down the tree, one name at a time; a folder not yet read is not found
    const FileTree& tree = *scanner.tree();
    NodeIndex node = tree.root();
    for (const QByteArray& name : path.mid(prefix.size()).split('/')) {
        if (name.isEmpty())
            continue;
        NodeIndex found = noNode;
        for (NodeIndex child = tree.node(node).firstChild; child != noNode; child = tree.node(child).nextSibling) {
            if (tree.node(child).isFolder() && tree.nameBytes(child) == name) {
                found = child;
                break;
            }
        }
        if (found == noNode)
            return noNode;
        node = found;
    }
    return node;
}

ViewWindow* ViewManager::openView(const QString& path)
{
    const QByteArray place = QFile::encodeName(QDir::cleanPath(path));
    Scanner* scanner = nullptr;
    NodeIndex focus = noNode;
    for (MasterScan& scan : m_scans) {
        focus = findFocus(*scan.scanner, place);
        if (focus != noNode) {
            scanner = scan.scanner.get();
            ++scan.views;
            break;
        }
    }
    if (!scanner) {
        auto created = std::make_unique<Scanner>(MountTable::readSystem());
        QString error;
        if (!created->start(place, &error)) {
            QMessageBox::warning(m_window, QStringLiteral("Chrono Disk Map"),
                                 QStringLiteral("Cannot scan \"%1\".\n%2").arg(path, error));
            return nullptr;
        }
        scanner = created.get();
        focus = scanner->tree()->root();
        connect(scanner, &Scanner::finished, this, &ViewManager::updateMasterStatus);
        m_scans.push_back({std::move(created), 1});
    }

    auto* view = new ViewWindow(m_settings, scanner, focus);
    QMdiArea* area = m_window->viewArea();
    const bool first = area->subWindowList().isEmpty();
    QMdiSubWindow* frame = area->addSubWindow(view);
    frame->setAttribute(Qt::WA_DeleteOnClose);
    frame->setWindowIcon(QIcon(QStringLiteral(":/chrono-disk-map.svg")));
    connect(view, &QWidget::windowTitleChanged, m_window, &MainWindow::updateTitle);
    connect(view, &ViewWindow::navigationChanged, this, &ViewManager::updateActions);
    connect(view, &ViewWindow::filteringChanged, this, &ViewManager::updateMasterStatus);
    m_views.append(view);
    connect(frame, &QMdiSubWindow::windowStateChanged, m_window, &MainWindow::updateTitle);
    // The view inside the frame still exists when the frame reports its end: it leaves the list first
    connect(frame, &QObject::destroyed, this, [this, scanner, view] {
        m_views.removeAll(view);
        viewClosed(scanner);
    });
    if (first) {
        frame->showMaximized();  // the first view fills the view area, as the reference shows it
    } else {
        frame->show();
        area->tileSubWindows();  // a second view tiles the views (12.3)
    }
    area->setActiveSubWindow(frame);
    updateMasterStatus();
    updateActions();
    return view;
}

ViewWindow* ViewManager::activeView() const
{
    QMdiSubWindow* frame = m_window->viewArea()->activeSubWindow();
    return frame ? qobject_cast<ViewWindow*>(frame->widget()) : nullptr;
}

void ViewManager::viewClosed(Scanner* scanner)
{
    for (auto scan = m_scans.begin(); scan != m_scans.end(); ++scan) {
        if (scan->scanner.get() == scanner && --scan->views == 0) {
            m_scans.erase(scan);  // the last view on a master scan frees it (12.4)
            break;
        }
    }
    updateMasterStatus();
    updateActions();
    m_window->updateTitle();
}

void ViewManager::updateMasterStatus()
{
    // The running scans together: their found space against their expected space; scans of a plain folder, whose
    // total is unknown, add nothing, and with only those the status is text only
    bool scanning = false;
    qint64 found = 0;
    qint64 expected = 0;
    for (const MasterScan& scan : m_scans) {
        if (!scan.scanner->isRunning())
            continue;
        scanning = true;
        if (scan.scanner->progress() >= 0) {
            expected += scan.scanner->expectedSize();
            found += std::min(scan.scanner->tree()->node(scan.scanner->tree()->root()).diskSize,
                              scan.scanner->expectedSize());
        }
    }
    if (!scanning) {
        m_statusTimer.stop();
        bool filtering = false;
        m_views.removeAll(nullptr);
        for (const QPointer<ViewWindow>& view : m_views)
            filtering = filtering || view->isFiltering();
        m_window->setMasterStatus(filtering ? QStringLiteral("Filtering...") : QStringLiteral("Ready"));
        return;
    }
    if (!m_statusTimer.isActive())
        m_statusTimer.start();
    const double progress = expected > 0 ? std::min(0.99, static_cast<double>(found) / expected) : -1;
    m_window->setMasterStatus(QStringLiteral("Scanning..."), progress);
}

void ViewManager::updateActions()
{
    const bool anyView = !m_window->viewArea()->subWindowList().isEmpty();
    for (QAction* action : {m_window->closeViewAction, m_window->tileHorizontallyAction,
                            m_window->tileVerticallyAction, m_window->cascadeAction, m_window->minimizeAllAction})
        action->setEnabled(anyView);
    const ViewWindow* view = activeView();
    m_window->backAction->setEnabled(view && view->canGoBack());
    m_window->forwardAction->setEnabled(view && view->canGoForward());
    m_window->upperLevelAction->setEnabled(view && view->canGoUp());  // disabled at the top of the scan (2.2.2)
    m_window->homeAction->setEnabled(view && view->canGoUp());
    for (QAction* action : {m_window->tagActions[0], m_window->tagActions[1], m_window->tagActions[2],
                            m_window->tagActions[3], m_window->removeTagsAction})
        action->setEnabled(view != nullptr);
    m_window->lessDetailAction->setEnabled(view && view->detailLevel() > 1);
    m_window->moreDetailAction->setEnabled(view && view->detailLevel() < 15);
    // The toggles show the active view's own state, drawn pressed in when on (2.2.3)
    m_window->fileClassesAction->setEnabled(view);
    m_window->freeSpaceAction->setEnabled(view);
    m_window->unknownSpaceAction->setEnabled(view);
    m_window->fileClassesAction->setChecked(view && view->map()->fileClassesStyle());
    m_window->freeSpaceAction->setChecked(view && view->map()->showFreeSpace());
    m_window->unknownSpaceAction->setChecked(view && view->map()->showUnknownSpace());
}
