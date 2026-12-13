#include "ui/view_manager.h"

#include "core/mount_table.h"
#include "core/scanner.h"
#include "ui/app_settings.h"
#include "ui/export_window.h"
#include "ui/log_console.h"
#include "ui/settings/appearance.h"
#include "ui/settings/settings_window.h"
#include "c_about_box.h"
#include "core/release_check.h"
#include "core/version.h"
#include "ui/window_place.h"
#include "ui/settings/program_scale.h"
#include "ui/settings/theme.h"
#include "ui/program_restart.h"
#include "ui/update_available_dialog.h"
#include "ui/updater.h"
#include "ui/main_window.h"
#include "ui/map_widget.h"
#include "ui/view_window.h"
#include "ui/language_switch.h"

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QIcon>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QMdiArea>
#include <QMenu>
#include <QMdiSubWindow>
#include "ui/c_message_box.h"
#include <QSettings>
#include <cstdio>

// --- Version ------------------------------------------------------------
// view_manager.cpp 2.0.54

// --- Version history ----------------------------------------------------
// v2.0.54: The About window is the shared CAboutBox, given the program's data, scaling, frame colour, update answers
//          and the path of LICENSE
// v1.0.43: Settings gets the main window's keyboard shortcuts
// v1.0.40: CMessageBox in place of QMessageBox (application-requirements.md 2.1)
// v1.0.34: showAbout: the About window; a found update closes it
// v1.0.33: The update offer, the Restart and the factory reset; Help > Check for updates checks by hand (Q59)
// v1.0.31: Edit > Preferences... opens the Settings window; its changes are shown at once, saved by OK and Apply;
//          closing the main window asks about unsaved settings first
// v1.0.29: Every text through tr(); the master status follows a change of language
// v0.3.24: More detail stops at the deepest level; the level shows in the status bar
// v0.3.23: The log never opens by itself
// v0.2.21: A run with autoclose reports a path it cannot open without a box that waits for a click
// v0.2.20: Edit > Configure: the settings change, are stored and reach every view
// v0.2.19: Opening a snapshot; the scan actions are off on a snapshot
// v0.2.18: File > Export to file opens the export window on the active view's focus
// v0.2.17: Change detection as set; scan warnings and notices to the log console; attention after a hidden scan
// v0.1.15: The new master scan and the scan of a view; the Windows menu's list of views
// v0.1.14: The keys of the colour tags
// v0.1.13: "Filtering..." while a view filters
// v0.0.12: The scans' combined progress in the master status
// v0.0.10: File Classes style, Show free space, Show unaccessible space act on the active view
// v0.0.9: Back, Forward, Upper level, Home, Less and More detail act on the active view
// v0.0.8: Initial release

ViewManager::ViewManager(MainWindow* window, AppSettings& settings)
    : m_window(window), m_settings(settings)
{
    connect(window, &MainWindow::scanRequested, this, [this](const QString& path) { openView(path); });
    connect(window, &MainWindow::snapshotRequested, this, [this](const QString& file, bool* opened) {
        const bool done = openSnapshot(file) != nullptr;
        if (opened)
            *opened = done;
    });
    connect(window->viewArea(), &QMdiArea::subWindowActivated, this, &ViewManager::updateActions);
    // The master status is written again in the new language when the language changes (8.4)
    chrono_disk_map::showTranslated(window, [this] { updateMasterStatus(); });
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
    connect(window->masterScanAction, &QAction::triggered, this, &ViewManager::newMasterScan);
    connect(window->configureAction, &QAction::triggered, this, &ViewManager::showPreferences);
    connect(window->aboutAction, &QAction::triggered, this, &ViewManager::showAbout);
    window->installEventFilter(this);
    connect(window->exportAction, &QAction::triggered, this, [this] {
        // The focus of the active view and everything below it, as its filter shows it (13.1.1)
        ViewWindow* view = activeView();
        if (!view)
            return;
        ExportWindow exporter(*view->scanner()->tree(), view->map()->focus(), &view->filterRun(), m_window);
        exporter.exec();
    });
    connect(window->scanViewAction, &QAction::triggered, this, &ViewManager::scanActiveView);
    connect(window->windowsMenu(), &QMenu::aboutToShow, this, &ViewManager::listViewsInMenu);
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
    return scanner.findFolder(path);
}

ViewWindow* ViewManager::openView(const QString& path)
{
    const QByteArray place = QFile::encodeName(QDir::cleanPath(path));
    Scanner* scanner = nullptr;
    NodeIndex focus = noNode;
    for (MasterScan& scan : m_scans) {
        if (scan.scanner->isSnapshot())
            continue;  // a snapshot is no scan of the disk as it is now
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
            warn(tr("Cannot scan \"%1\".\n%2").arg(path, error));
            return nullptr;
        }
        scanner = created.get();
        focus = scanner->tree()->root();
        scanner->setChangesDetection(m_settings.changesDetection);
        connect(scanner, &Scanner::finished, this, &ViewManager::updateMasterStatus);
        connect(scanner, &Scanner::changesStarted, this, &ViewManager::updateMasterStatus);
        connect(scanner, &Scanner::finished, this, [this, scanner] {
            // Only the end of a scan asks for attention, not the reading of changes (4.8)
            if (!scanner->readChangesOnly() && m_settings.flashWindowAfterScan)
                m_window->askAttentionIfHidden();
        });
        connect(scanner, &Scanner::warning, this, [this](const QString& text) {
            if (m_settings.logScanWarnings)
                m_window->logConsole()->addLine(text);
        });
        connect(scanner, &Scanner::notice, this, [this](const QString& text) {
            m_window->logConsole()->addLine(text);
        });
        m_scans.push_back({std::move(created), 1});
    }
    return addView(scanner, focus);
}

void ViewManager::applySettings(const AppSettings& settings)
{
    showSettings(settings);
    m_settings.save();
}

void ViewManager::setAppearance(QSettings* store, chrono_disk_map::Appearance* appearance)
{
    m_store = store;
    m_appearance = appearance;
}

void ViewManager::showPreferences()
{
    if (!m_preferences) {
        if (!m_appearance) {
            m_ownStore = std::make_unique<QSettings>();
            m_ownAppearance = std::make_unique<chrono_disk_map::Appearance>(*m_ownStore);
            m_store = m_ownStore.get();
            m_appearance = m_ownAppearance.get();
        }
        // A window, not a dialog box: the map stays in use while it is open, and shows every change at once
        // (application-requirements.md 2.2, 5.2)
        m_preferences = new chrono_disk_map::SettingsWindow(*m_store, *m_appearance, m_settings, m_updater, m_window,
                                                            m_window->keyboardShortcuts());
        // Delete All Settings: the program starts again with no settings files, through the one restart (12.2)
        connect(m_preferences, &chrono_disk_map::SettingsWindow::factoryResetRequested, this,
                [] { chrono_disk_map::requestRestart(true); });
        m_preferences->setAttribute(Qt::WA_DeleteOnClose);
        connect(m_preferences, &chrono_disk_map::SettingsWindow::mapShown, this, &ViewManager::showSettings);
        // The window saved them already
        connect(m_preferences, &chrono_disk_map::SettingsWindow::mapSaved, this, &ViewManager::showSettings);
    }
    m_preferences->show();
    m_preferences->raise();
    m_preferences->activateWindow();
}

void ViewManager::setUpdater(chrono_disk_map::Updater* updater)
{
    m_updater = updater;
    connect(updater, &chrono_disk_map::Updater::offered, this, &ViewManager::offerUpdate);
    // Restart after the install, through the program's one restart (application-requirements.md 11.5): the event loop
    // ends at once, without asking any window to close; a running scan ends with the program
    connect(updater, &chrono_disk_map::Updater::quitRequested, this, [] { chrono_disk_map::requestRestart(false); });
}

namespace {

// The file LICENSE of the installation package (application-requirements.md 16 item 5, 18.2): beside the program on
// Windows, in the package's documentation folder on Linux, the project's own for a copy that runs from its source.
QString licenseFilePath()
{
    const QString folder = QCoreApplication::applicationDirPath();
#ifdef Q_OS_WIN
    if (QFileInfo::exists(folder + QStringLiteral("/LICENSE"))) {
        return folder + QStringLiteral("/LICENSE");
    }
#else
    if (QDir::cleanPath(folder) == QStringLiteral("/opt/chrono-disk-map")) {
        return QStringLiteral("/usr/share/doc/chrono-disk-map/LICENSE");
    }
#endif
    return QStringLiteral(CHRONO_DISK_MAP_SOURCE_LICENSE);
}

} // namespace

void ViewManager::showAbout()
{
    if (!m_about) {
        if (!m_store) {
            m_ownStore = std::make_unique<QSettings>();
            m_store = m_ownStore.get();
        }
        if (!m_updater) {
            m_ownUpdater = std::make_unique<chrono_disk_map::Updater>(*m_store);
            setUpdater(m_ownUpdater.get());
        }
        // The shared About window (application-requirements.md 16): the program's scaling and frame colour, its data
        CAboutBox::setScaling([](int pixelsAtFullSize) { return chrono_disk_map::scaledSize(pixelsAtFullSize); });
        CAboutBox::setFrameColour([] { return chrono_disk_map::themeColour(chrono_disk_map::ThemeColour::Frame); });
        CAboutBox::Program program;
        program.displayName = QStringLiteral("Chrono Disk Map");
        program.version = chrono_disk_map::programVersion();
        program.firstReleaseYear = 2026;
        program.repositoryUrl = chrono_disk_map::repositoryPage.toString();
        program.icon = QIcon(QStringLiteral(":/chrono-disk-map.svg"));
        program.licenseFile = licenseFilePath();
        auto* about = new CAboutBox(program, m_window);
        about->setAttribute(Qt::WA_DeleteOnClose);
        chrono_disk_map::whenScaled(about, [about] { about->rescale(); });
        // Its size and place kept, as every window's (2.3)
        new chrono_disk_map::WindowPlace(about, QStringLiteral("about"));
        // Check for Update always checks, even when Settings > General says Never (11.2); a found update is offered
        // in its own box, the other answers stand beside the button (11.6)
        connect(about, &CAboutBox::checkForUpdateRequested, m_updater, &chrono_disk_map::Updater::checkNow);
        chrono_disk_map::Updater* updater = m_updater;
        const auto showAnswer = [about, updater] {
            using State = chrono_disk_map::Updater::State;
            const State state = updater->state();
            const bool own = state == State::Checking || state == State::Current || state == State::Unreachable
                             || state == State::NotInstalled;
            about->setUpdateAnswer(own ? updater->message() : QString());
        };
        connect(m_updater, &chrono_disk_map::Updater::stateChanged, about, showAnswer);
        chrono_disk_map::showTranslated(about, showAnswer);
        m_about = about;
    }
    m_about->show();
    m_about->raise();
    m_about->activateWindow();
}

void ViewManager::offerUpdate(bool byHand)
{
    if (!m_updateDialog)
        m_updateDialog = new chrono_disk_map::UpdateAvailableDialog(*m_updater, m_window);
    if (byHand) {
        // Asked for in the About window: it closes and the update comes forward (11.6 item 3)
        if (m_about)
            m_about->close();
        m_updateWaiting = false;
        m_updateDialog->show();
        m_updateDialog->raise();
        m_updateDialog->activateWindow();
        return;
    }
    if (!m_updateDialog->isVisible()) {
        m_updateWaiting = true;
        offerWaitingUpdate();
    }
}

void ViewManager::offerWaitingUpdate()
{
    // An update to offer, or one installed that waits for Restart: an automatic check brings that back too (11.4
    // step 4 item 4)
    const auto state = m_updater->state();
    if (!m_updateWaiting
        || (state != chrono_disk_map::Updater::State::Available && state != chrono_disk_map::Updater::State::Installed)) {
        m_updateWaiting = false;
        return;
    }
    // Only while the main window is on screen and no other dialog box waits for an answer (11.4 item 4)
    if (!m_window->isVisible() || m_window->isMinimized() || QApplication::activeModalWidget() != nullptr) {
        constexpr int lookAgainMilliseconds = 1000;
        QTimer::singleShot(lookAgainMilliseconds, this, &ViewManager::offerWaitingUpdate);
        return;
    }
    m_updateWaiting = false;
    m_updateDialog->showQuietly();
}

bool ViewManager::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_window && event->type() == QEvent::Close && m_preferences && m_preferences->isVisible()) {
        m_preferences->cancel();
        if (m_preferences && m_preferences->isVisible()) {
            // The person chose to stay in Settings: nothing closes
            event->ignore();
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}

void ViewManager::showSettings(const AppSettings& settings)
{
    m_settings = settings;
    for (MasterScan& scan : m_scans)
        scan.scanner->setChangesDetection(m_settings.changesDetection);  // a snapshot keeps none
    m_views.removeAll(nullptr);
    for (const QPointer<ViewWindow>& view : std::as_const(m_views))
        view->settingsChanged();
    updateActions();
}

void ViewManager::warn(const QString& text)
{
    if (!m_unattended) {
        CMessageBox::warning(m_window, QStringLiteral("Chrono Disk Map"), text);
        return;
    }
    std::fprintf(stderr, "%s\n", text.toLocal8Bit().constData());
    m_window->logConsole()->addLine(QString(text).replace(QLatin1Char('\n'), QLatin1Char(' ')));
}

ViewWindow* ViewManager::openSnapshot(const QString& file)
{
    auto created = std::make_unique<Scanner>(MountTable{});
    QString error;
    // A snapshot of a whole disk takes a moment to read: the busy cursor says so
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool loaded = created->loadSnapshot(file, &error);
    QApplication::restoreOverrideCursor();
    if (!loaded) {
        warn(tr("Cannot open the snapshot \"%1\".\n%2").arg(file, error));
        return nullptr;
    }
    Scanner* scanner = created.get();
    m_scans.push_back({std::move(created), 1});
    return addView(scanner, scanner->tree()->root());
}

ViewWindow* ViewManager::addView(Scanner* scanner, NodeIndex focus)
{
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

void ViewManager::newMasterScan()
{
    ViewWindow* view = activeView();
    if (!view)
        return;
    // The scan is thrown away and its start place scanned again; every view on it follows (4.9)
    Scanner* scanner = view->scanner();
    QString error;
    if (!scanner->start(scanner->startPlace(), &error)) {
        CMessageBox::warning(m_window, QStringLiteral("Chrono Disk Map"),
                             tr("Cannot scan \"%1\" again.\n%2")
                                 .arg(QFile::decodeName(scanner->startPlace()), error));
        return;
    }
    updateMasterStatus();
    updateActions();
}

void ViewManager::scanActiveView()
{
    ViewWindow* view = activeView();
    if (!view)
        return;
    // Only the focus folder of the active view is read again, into the master scan (4.9)
    view->scanner()->rescan(view->map()->focus());
    view->updateState();
    updateMasterStatus();
    updateActions();
}

void ViewManager::listViewsInMenu()
{
    // One item per open view, named by its path, the active one checked (3.3)
    QMenu* menu = m_window->windowsMenu();
    for (QAction* action : m_viewListActions)
        menu->removeAction(action);
    qDeleteAll(m_viewListActions);
    m_viewListActions.clear();
    QMdiArea* area = m_window->viewArea();
    const QList<QMdiSubWindow*> frames = area->subWindowList();
    if (frames.isEmpty())
        return;
    m_viewListActions.append(menu->addSeparator());
    for (QMdiSubWindow* frame : frames) {
        auto* view = qobject_cast<ViewWindow*>(frame->widget());
        if (!view)
            continue;
        // "&" would mark a shortcut letter in a menu: doubled, it shows as itself
        QString text = view->scanner()->tree()->path(view->map()->focus());
        QAction* item = menu->addAction(text.replace(QLatin1Char('&'), QStringLiteral("&&")));
        item->setCheckable(true);
        item->setChecked(frame == area->activeSubWindow());
        connect(item, &QAction::triggered, this, [area, frame = QPointer<QMdiSubWindow>(frame)] {
            if (frame)
                area->setActiveSubWindow(frame);
        });
        m_viewListActions.append(item);
    }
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
        m_window->setMasterStatus(filtering ? tr("Filtering...") : tr("Ready"));
        return;
    }
    if (!m_statusTimer.isActive())
        m_statusTimer.start();
    const double progress = expected > 0 ? std::min(0.99, static_cast<double>(found) / expected) : -1;
    m_window->setMasterStatus(tr("Scanning..."), progress);
}

void ViewManager::updateActions()
{
    const bool anyView = !m_window->viewArea()->subWindowList().isEmpty();
    for (QAction* action : {m_window->exportAction, m_window->closeViewAction, m_window->tileHorizontallyAction,
                            m_window->tileVerticallyAction, m_window->cascadeAction, m_window->minimizeAllAction,
                            m_window->masterScanAction, m_window->scanViewAction})
        action->setEnabled(anyView);
    const ViewWindow* view = activeView();
    // A snapshot is never scanned again, and has no free space of today to show (13.2)
    const bool snapshot = view && view->scanner()->isSnapshot();
    if (snapshot) {
        m_window->masterScanAction->setEnabled(false);
        m_window->scanViewAction->setEnabled(false);
    }
    m_window->backAction->setEnabled(view && view->canGoBack());
    m_window->forwardAction->setEnabled(view && view->canGoForward());
    m_window->upperLevelAction->setEnabled(view && view->canGoUp());  // disabled at the top of the scan (2.2.2)
    m_window->homeAction->setEnabled(view && view->canGoUp());
    for (QAction* action : {m_window->tagActions[0], m_window->tagActions[1], m_window->tagActions[2],
                            m_window->tagActions[3], m_window->removeTagsAction})
        action->setEnabled(view != nullptr);
    m_window->lessDetailAction->setEnabled(view && view->detailLevel() > 1);
    m_window->moreDetailAction->setEnabled(view && view->canAddDetail());
    m_window->showDetailLevel(view ? view->detailLevel() : 0);
    // The toggles show the active view's own state, drawn pressed in when on (2.2.3)
    m_window->fileClassesAction->setEnabled(view);
    m_window->freeSpaceAction->setEnabled(view && !snapshot);
    m_window->unknownSpaceAction->setEnabled(view && !snapshot);
    m_window->fileClassesAction->setChecked(view && view->map()->fileClassesStyle());
    m_window->freeSpaceAction->setChecked(view && view->map()->showFreeSpace());
    m_window->unknownSpaceAction->setChecked(view && view->map()->showUnknownSpace());
}
