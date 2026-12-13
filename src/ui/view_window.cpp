#include "ui/view_window.h"
#include "ui/settings/program_scale.h"
#include "ui/settings/scaled_sizes.h"

#include "core/desktop_entry.h"
#include "core/launcher.h"
#include "core/root_mode.h"
#include "core/scanner.h"
#include "core/service_menus.h"
#include "core/size_text.h"
#include "ui/app_settings.h"
#include "ui/file_clipboard.h"
#include "ui/file_manager.h"
#include "ui/settings/theme.h"
#include "ui/language_switch.h"
#include "ui/map_widget.h"
#include "ui/properties_dialog.h"
#include "ui/status_progress.h"

#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QInputDialog>
#include <QMimeDatabase>
#include <QMap>
#include <QMenu>
#include "ui/c_message_box.h"
#include <QUrl>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProcess>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// view_window.cpp 1.0.40

// --- Version history ----------------------------------------------------
// v1.0.40: CMessageBox in place of QMessageBox (application-requirements.md 2.1)
// v1.0.31: A filter text in the danger colour follows a change of theme (P1)
// v1.0.30: Every size at 100%, scaled with the UI scaling (application-requirements.md 10)
// v1.0.29: Every text through tr(), the filter row and the status set again on a change of language
// v1.0.28: A filter that cannot be read turns the theme's danger colour
// v0.3.26: Open containing folder selects the element in the file manager
// v0.3.25: Every icon is drawn by us, none taken from the desktop's theme
// v0.3.24: The detail level stops at the deepest level below the focus
// v0.3.23: As root, Rename and Move to Trash are off
// v0.2.21: A filter from the command line
// v0.2.20: Changed settings reach an open view: the map, and a filter that names a file class
// v0.2.19: A snapshot's title and status say "Snapshot"; it offers no Rename or Move to Trash
// v0.2.17: Changes on the disk: the filter follows, the changed elements flash; "full scan..." only for a scan
// v0.1.16: The full right-click menu: Open with, terminal, the actions of installed programs, Compress, Extract,
//          Send to device, Copy, Cut, Rename, Properties
// v0.1.15: Keeping the place by its path through a new master scan or a scan of the view
// v0.1.14: The right-click menu, Move to Trash, the colour tags
// v0.1.13: The filter: applying it in portions, its progress, a filter that cannot be read in red
// v0.0.10: The colour style and the free and unknown space of the view
// v0.0.9: Navigation: zoom in, Back, Forward, Upper level, Home; the detail level
// v0.0.8: Initial release

ViewWindow::ViewWindow(const AppSettings& settings, Scanner* scanner, NodeIndex focus, QWidget* parent)
    : QWidget(parent), m_scanner(scanner), m_settings(settings)
{
    auto* filterLabel = new QLabel(this);
    m_filter = new QLineEdit(this);
    m_filterButton = new QPushButton(this);
    m_filterButton->setEnabled(false);  // until the text differs from the applied filter (8.1)
    m_status = new StatusProgress(this);
    m_status->setAlignment(Qt::AlignCenter);
    auto* row = new QHBoxLayout;
    chrono_disk_map::setScaledMargins(row, QMargins(2, 1, 2, 1));
    chrono_disk_map::setScaledSpacing(row, 4);
    row->addWidget(filterLabel);
    row->addWidget(m_filter, 1);
    row->addWidget(m_filterButton);
    row->addWidget(m_status);

    m_map = new MapWidget(settings, this);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addLayout(row);
    layout->addWidget(m_map, 1);
    m_map->setScan(scanner, focus);
    m_map->setFilterRun(&m_filterRun);
    connect(scanner, &Scanner::finished, this, &ViewWindow::updateState);
    // The elements the scan adds in its last moments are filtered too
    connect(scanner, &Scanner::finished, this, &ViewWindow::startFilterWork);
    connect(scanner, &Scanner::finished, this, &ViewWindow::detailMayHaveChanged);
    connect(m_filter, &QLineEdit::textChanged, this,
            [this](const QString& text) { m_filterButton->setEnabled(text != m_appliedFilter); });
    connect(m_filter, &QLineEdit::returnPressed, this, &ViewWindow::applyFilter);
    connect(m_filterButton, &QPushButton::clicked, this, &ViewWindow::applyFilter);
    m_filterTimer.setInterval(10);
    connect(&m_filterTimer, &QTimer::timeout, this, &ViewWindow::filterSome);
    connect(m_map, &MapWidget::zoomRequested, this, &ViewWindow::zoomInto);
    connect(m_map, &MapWidget::backRequested, this, &ViewWindow::goBack);
    connect(m_map, &MapWidget::forwardRequested, this, &ViewWindow::goForward);
    connect(m_map, &MapWidget::menuRequested, this, &ViewWindow::showMenu);
    connect(scanner, &Scanner::elementRemoved, this, &ViewWindow::elementRemoved);
    connect(scanner, &Scanner::elementRemoved, this, &ViewWindow::detailMayHaveChanged);
    connect(scanner, &Scanner::tagsChanged, this, &ViewWindow::tagsChanged);
    connect(scanner, &Scanner::elementRenamed, this, [this] {
        // A name filter may now show it or not; the title shows the new path
        if (m_filterRun.isActive())
            refilter();
        updateState();
    });
    connect(scanner, &Scanner::changesApplied, this, [this](const QList<NodeIndex>& changed) {
        // Sizes changed and elements came: a filter counts the changed files again, and filters the new ones as they
        // come, without starting over (a busy disk would otherwise keep it filtering); the changed blocks light up
        if (m_filterRun.isActive()) {
            for (const NodeIndex node : changed)
                m_filterRun.updateFile(node);
            startFilterWork();
        }
        m_map->flashElements(changed);
        detailMayHaveChanged();
        updateState();
    });
    connect(scanner, &Scanner::aboutToReplaceTree, this, &ViewWindow::aboutToReplaceTree);
    connect(scanner, &Scanner::treeReplaced, this, &ViewWindow::treeReplaced);
    connect(scanner, &Scanner::rescanStarted, this, [this] { leaveRemovedElements(true); });
    m_findTimer.setInterval(100);
    connect(&m_findTimer, &QTimer::timeout, this, &ViewWindow::findWantedFocus);
    // Every text in the language in use, and again when it changes; the status is as wide as its longest text in
    // that language (application-requirements.md 8.4)
    chrono_disk_map::showTranslated(this, [this, filterLabel] {
        filterLabel->setText(tr("Filter"));
        m_filter->setToolTip(tr("Look at \"Help/Filtering help\" to learn how to filter"));
        m_filterButton->setText(tr("Filter"));
        updateState();
    });
    // The status is as wide as its longest text in the language and the font in use, after a change of scale too
    // (10.5 item 6); a change of language measures it again as well
    const auto measureStatus = [this] {
        m_status->setFixedWidth(m_status->fontMetrics().horizontalAdvance(tr("filtering %1%").arg(100))
                                + chrono_disk_map::scaledSize(12));
    };
    chrono_disk_map::whenScaled(m_status, measureStatus);
    chrono_disk_map::showTranslated(m_status, measureStatus);
}

void ViewWindow::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange && m_filter
        && m_filter->palette().isBrushSet(QPalette::Active, QPalette::Text)) {
        QPalette colours = m_filter->palette();
        colours.setColor(QPalette::Text, chrono_disk_map::themeColour(chrono_disk_map::ThemeColour::Danger));
        m_filter->setPalette(colours);
    }
}

bool ViewWindow::canGoUp() const
{
    return m_map->focus() != m_scanner->tree()->root();
}

int ViewWindow::detailLevel() const
{
    return m_map->detailLevel();
}

void ViewWindow::showFocus(NodeIndex focus, bool animate, NodeIndex select)
{
    // A place the person goes to wins over the place the view was waiting to find again
    m_findTimer.stop();
    m_wantedFocus.clear();
    m_map->setFocusNode(focus, animate);
    m_map->setSelected(select);
    updateState();
    emit navigationChanged();
}

void ViewWindow::zoomInto(NodeIndex folder)
{
    if (folder == m_map->focus())
        return;
    m_back.append(m_map->focus());
    m_forward.clear();
    showFocus(folder, true, noNode);
}

void ViewWindow::goBack()
{
    if (m_back.isEmpty())
        return;
    const NodeIndex left = m_map->focus();
    m_forward.append(left);
    showFocus(m_back.takeLast(), false, left);  // the folder that was left stays selected (6.2)
}

void ViewWindow::goForward()
{
    if (m_forward.isEmpty())
        return;
    const NodeIndex left = m_map->focus();
    m_back.append(left);
    showFocus(m_forward.takeLast(), false, left);
}

void ViewWindow::goUp()
{
    if (!canGoUp())
        return;
    const NodeIndex left = m_map->focus();
    m_back.append(left);
    m_forward.clear();
    showFocus(m_scanner->tree()->node(left).parent, false, left);
}

void ViewWindow::goHome()
{
    const NodeIndex root = m_scanner->tree()->root();
    if (m_map->focus() == root)
        return;
    m_back.append(m_map->focus());
    m_forward.clear();
    showFocus(root, false, noNode);
}

void ViewWindow::setFileClassesStyle(bool on)
{
    m_map->setFileClassesStyle(on);
    emit navigationChanged();
}

void ViewWindow::setShowFreeSpace(bool on)
{
    m_map->setShowFreeSpace(on);
    emit navigationChanged();
}

void ViewWindow::setShowUnknownSpace(bool on)
{
    m_map->setShowUnknownSpace(on);
    emit navigationChanged();
}

void ViewWindow::lessDetail()
{
    m_map->setDetailLevel(m_map->detailLevel() - 1);
    emit navigationChanged();
}

void ViewWindow::moreDetail()
{
    if (!m_map->canAddDetail())  // nothing deeper to draw below the focus
        return;
    m_map->setDetailLevel(m_map->detailLevel() + 1);
    emit navigationChanged();
}

void ViewWindow::detailMayHaveChanged()
{
    // The depth below the focus is known (scan done) or changed (on the disk): the level and its buttons follow
    m_map->fitDetailLevel();
    emit navigationChanged();
}

bool ViewWindow::canAddDetail() const
{
    return m_map->canAddDetail();
}

void ViewWindow::applyFilter()
{
    const QString text = m_filter->text();
    std::vector<FilterClass> classes;
    for (const FileClass& fileClass : m_settings.fileClasses)
        classes.push_back({fileClass.description, fileClass.extensions, fileClass.executables});
    Filter filter;
    QPalette colours = m_filter->palette();
    if (!filter.parse(text, classes)) {
        // A condition that cannot be read: the text turns red, the last valid filter stays (8.6.9)
        colours.setColor(QPalette::Text, chrono_disk_map::themeColour(chrono_disk_map::ThemeColour::Danger));
        m_filter->setPalette(colours);
        return;
    }
    m_filter->setPalette(QPalette());
    m_appliedFilter = text;
    m_filterButton->setEnabled(false);
    if (filter.isEmpty())
        m_filterRun.stop();
    else
        m_filterRun.start(*m_scanner->tree(), filter, QDateTime::currentSecsSinceEpoch());
    m_shownPercent = -1;
    m_map->refresh();
    startFilterWork();
    updateState();
    emit filteringChanged();
}

void ViewWindow::refilter()
{
    // The same filter again, from the start, after the tree or the tags changed
    if (!m_filterRun.isActive())
        return;
    const Filter filter = m_filterRun.filter();
    m_filterRun.start(*m_scanner->tree(), filter, QDateTime::currentSecsSinceEpoch());
    m_shownPercent = -1;
    startFilterWork();
    updateState();
    emit filteringChanged();
}

void ViewWindow::toggleTag(int tag)
{
    NodeIndex target = m_map->selected();
    if (target == noNode)
        target = m_map->hovered();
    if (target == noNode || m_scanner->tree()->node(target).flags & NodeFlag::removed)
        return;
    const int current = m_scanner->tree()->node(target).tag();
    m_scanner->setTag(target, current == tag ? 0 : tag);
}

void ViewWindow::removeAllTags()
{
    if (m_filterRun.isFiltering()) {
        // The tags may not change under a running filter (9.6)
        CMessageBox::information(this, tr("Tag Consistency Check"),
                                 tr("Please wait the end of filtering process"));
        return;
    }
    m_scanner->removeTagsBelow(m_map->focus());
}

void ViewWindow::tagsChanged()
{
    if (m_filterRun.isActive() && m_filterRun.filter().usesTags())
        refilter();
    m_map->refresh();
}

void ViewWindow::showMenu(NodeIndex node, const QPoint& globalPosition)
{
    QMenu menu(this);
    fillMenu(menu, node);
    menu.exec(globalPosition);
}

void ViewWindow::fillMenu(QMenu& menu, NodeIndex node)
{
    // The menu of an element (SPECIFICATION.md 6.5): what Linux offers for a file, in the order of the file managers;
    // what does not apply to the element is left out
    const FileTree& tree = *m_scanner->tree();
    const QString path = tree.path(node);
    const bool folder = tree.node(node).isFolder();
    const QMimeType kind = folder ? QMimeDatabase().mimeTypeForName(QStringLiteral("inode/directory"))
                                  : QMimeDatabase().mimeTypeForFile(path);
    auto failed = [this](const QString& what) {
        CMessageBox::warning(this, QStringLiteral("Chrono Disk Map"), tr("%1 could not be started.").arg(what));
    };
    auto icon = [](const QString& name) { return name.startsWith(QLatin1Char('/')) ? QIcon(name)
                                                                                   : QIcon::fromTheme(name); };

    menu.addAction(tr("Open"), this,
                   [path] { QDesktopServices::openUrl(QUrl::fromLocalFile(path)); });
    // Open with: filled when it opens, so the menu itself opens at once
    QMenu* openWith = menu.addMenu(tr("Open with"));
    openWith->setObjectName(QStringLiteral("openWith"));
    connect(openWith, &QMenu::aboutToShow, this, [this, openWith, kind, path, icon, failed] {
        if (!openWith->isEmpty())
            return;
        const std::vector<Application> installed = installedApplications();
        for (const Application& application : applicationsFor(kind, installed)) {
            openWith->addAction(icon(application.icon), application.name, this, [application, path, failed] {
                if (!launchApplication(application, path))
                    failed(application.name);
            });
        }
        openWith->addSeparator();
        openWith->addAction(tr("Other Application..."), this, [this, installed, path, failed] {
            QStringList names;
            std::vector<Application> shown;
            for (const Application& application : installed) {
                if (application.shown) {
                    names << application.name;
                    shown.push_back(application);
                }
            }
            bool chosen = false;
            const QString name = QInputDialog::getItem(this, tr("Open with"),
                                                       tr("Open \"%1\" with:").arg(QFileInfo(path).fileName()),
                                                       names, 0, false, &chosen);
            const qsizetype index = names.indexOf(name);
            if (chosen && index >= 0 && !launchApplication(shown[static_cast<std::size_t>(index)], path))
                failed(name);
        });
    });
    menu.addAction(tr("Open containing folder"), this, [path] { showInFileManager(path); });
    if (!terminalCommand().isEmpty()) {
        menu.addAction(QIcon(QStringLiteral(":/icon-menu-terminal.svg")), tr("Open Terminal Here"),
                       this, [path, failed] {
            const QFileInfo info(path);
            if (!openTerminalIn(info.isDir() ? path : info.absolutePath()))
                failed(tr("The terminal"));
        });
    }

    // The actions installed programs add: at the top level, in their own submenus, or under "Actions"
    menu.addSeparator();
    QMap<QString, QMenu*> submenus;
    for (const ServiceAction& action : serviceActionsFor(kind, folder)) {
        QMenu* into = &menu;
        if (!action.topLevel) {
            const QString title = action.submenu.isEmpty() ? tr("Actions") : action.submenu;
            if (!submenus.contains(title))
                submenus.insert(title, menu.addMenu(title));
            into = submenus.value(title);
        }
        into->addAction(icon(action.icon), action.name, this, [action, path, failed] {
            if (!launchServiceAction(action, path))
                failed(action.name);
        });
    }
    const ArchiveTool tool = archiveTool();
    if (tool == ArchiveTool::ark) {
        QMenu* compressMenu = menu.addMenu(QIcon(QStringLiteral(":/icon-menu-compress.svg")), tr("Compress"));
        for (const QString& suffix : {QStringLiteral("zip"), QStringLiteral("tar.gz")}) {
            compressMenu->addAction(tr("Here (as %1)").arg(suffix.toUpper()), this, [path, suffix, failed] {
                if (!compress(ArchiveTool::ark, path, suffix))
                    failed(QStringLiteral("Ark"));
            });
        }
    } else if (tool == ArchiveTool::fileRoller) {
        menu.addAction(tr("Compress..."), this, [path, failed] {
            if (!compress(ArchiveTool::fileRoller, path, QString()))
                failed(QStringLiteral("File Roller"));
        });
    }
    if (tool != ArchiveTool::none && !folder && isArchive(kind.name())) {
        menu.addAction(tr("Extract Here"), this, [path, tool, failed] {
            if (!extractHere(tool, path))
                failed(tr("The archive tool"));
        });
    }
    if (programExists(QStringLiteral("kdeconnect-cli")) && !folder) {
        // The devices are asked for when the submenu opens: KDE Connect may take a moment to answer
        QMenu* devices = menu.addMenu(QIcon(QStringLiteral(":/icon-menu-send-to-device.svg")), tr("Send to device"));
        connect(devices, &QMenu::aboutToShow, this, [this, devices, path, failed] {
            // Asked without waiting: the window goes on while KDE Connect answers
            devices->clear();
            devices->addAction(tr("Looking for devices..."))->setEnabled(false);
            auto* ask = new QProcess(devices);
            const QStringList command = reachableDevicesCommand();
            connect(ask, &QProcess::finished, devices, [this, devices, ask, path, failed] {
                devices->clear();
                const auto reachable = parseDevices(ask->readAllStandardOutput());
                for (const auto& [id, name] : reachable) {
                    devices->addAction(name, this, [id, name, path, failed] {
                        if (!sendToDevice(id, path))
                            failed(QStringLiteral("KDE Connect"));
                    });
                }
                if (reachable.isEmpty())
                    devices->addAction(tr("No device within reach"))->setEnabled(false);
                ask->deleteLater();
            });
            ask->start(command.first(), command.mid(1));
            // KDE Connect that does not answer within 3 seconds counts as no device
            QTimer::singleShot(3000, ask, [ask] {
                if (ask->state() != QProcess::NotRunning)
                    ask->kill();
            });
            connect(ask, &QProcess::errorOccurred, devices, [devices, ask](QProcess::ProcessError error) {
                if (error != QProcess::FailedToStart)
                    return;
                devices->clear();
                devices->addAction(tr("No device within reach"))->setEnabled(false);
                ask->deleteLater();
            });
        });
    }

    menu.addSeparator();
    menu.addAction(QIcon(QStringLiteral(":/icon-menu-copy.svg")), tr("Copy"), this,
                   [path] { copyFileToClipboard(path, false); });
    menu.addAction(QIcon(QStringLiteral(":/icon-menu-cut.svg")), tr("Cut"), this,
                   [path] { copyFileToClipboard(path, true); });
    menu.addAction(tr("Copy path"), this, [path] { QApplication::clipboard()->setText(path); });
    QAction* rename = menu.addAction(QIcon(QStringLiteral(":/icon-pencil.svg")), tr("Rename..."),
                                     this, [this, node] { renameElement(node); });
    // The place of the scan itself keeps its name; a snapshot is a picture of the past and never changes today's files
    rename->setEnabled(node != tree.root() && !m_scanner->isSnapshot() && !runsAsRoot());
    if (folder) {
        menu.addSeparator();
        QAction* zoom = menu.addAction(tr("Zoom in"), this, [this, node] { zoomInto(node); });
        zoom->setEnabled(node != m_map->focus());
    }
    menu.addSeparator();
    QAction* trash = menu.addAction(QIcon(QStringLiteral(":/icon-trash.svg")), tr("Move to Trash"),
                                    this, [this, node] { moveToTrash(node); });
    trash->setEnabled(node != tree.root() && !m_scanner->isSnapshot() && !runsAsRoot());  // the place of the scan itself stays
    menu.addSeparator();
    const char* colours[] = {QT_TR_NOOP("Red"), QT_TR_NOOP("Yellow"), QT_TR_NOOP("Green"), QT_TR_NOOP("Blue")};
    const int current = tree.node(node).tag();
    for (int tag = 1; tag <= 4; ++tag) {
        QAction* action = menu.addAction(tr(colours[tag - 1]), this,
                                         [this, node, tag] { m_scanner->setTag(node, tag); });
        action->setCheckable(true);
        action->setChecked(current == tag);
    }
    QAction* untag = menu.addAction(tr("Remove tag"), this, [this, node] { m_scanner->setTag(node, 0); });
    untag->setEnabled(current != 0);
    menu.addSeparator();
    menu.addAction(QIcon(QStringLiteral(":/icon-menu-properties.svg")), tr("Properties"), this,
                   [this, node] {
        PropertiesDialog properties(*m_scanner->tree(), node, this);
        properties.exec();
    });
}

void ViewWindow::renameElement(NodeIndex node)
{
    if (runsAsRoot())  // as root nothing on the disk is changed
        return;
    const FileTree& tree = *m_scanner->tree();
    if (node == tree.root() || tree.node(node).flags & NodeFlag::removed)
        return;
    const QString name = tree.name(node);
    bool chosen = false;
    const QString newName = QInputDialog::getText(this, tr("Rename"),
                                                  tr("New name for \"%1\":").arg(name),
                                                  QLineEdit::Normal, name, &chosen);
    if (!chosen || newName == name)
        return;
    QString error;
    if (!m_scanner->renameElement(node, newName, &error))
        CMessageBox::warning(this, tr("Rename"), tr("%1 Nothing was changed.").arg(error));
}

void ViewWindow::moveToTrash(NodeIndex node)
{
    if (runsAsRoot())  // as root nothing on the disk is changed
        return;
    const FileTree& tree = *m_scanner->tree();
    if (node == tree.root() || tree.node(node).flags & NodeFlag::removed)
        return;
    const QString path = tree.path(node);
    const QString name = tree.name(node);
    // The confirmation names the element and its whole size, also under a filter (6.5)
    const CMessageBox::StandardButton answer = CMessageBox::question(
        this, tr("Move to Trash"),
        tr("Move \"%1\" (%2) to the Trash?").arg(name, sizeText(tree.node(node).diskSize)),
        CMessageBox::Yes | CMessageBox::Cancel, CMessageBox::Cancel);
    if (answer != CMessageBox::Yes)
        return;
    if (!QFile::moveToTrash(path)) {
        CMessageBox::warning(this, tr("Move to Trash"),
                             tr("\"%1\" could not be moved to the Trash. Nothing was changed.").arg(path));
        return;
    }
    m_scanner->removeElement(node);
}

void ViewWindow::elementRemoved(NodeIndex index)
{
    // It went to the Trash or vanished from the disk: its place does not come back. A file is taken out of the
    // filter's counts on its own; a folder makes the filter count again
    const bool file = !m_scanner->tree()->node(index).isFolder();
    if (file && m_filterRun.isActive())
        m_filterRun.updateFile(index);
    leaveRemovedElements(false, !file);
}

void ViewWindow::aboutToReplaceTree()
{
    // The old tree can still be read: remember the place by its path, and let go of everything in that tree
    const NodeIndex focus = m_map->focus();
    m_wantedFocus = focus != m_scanner->tree()->root() ? m_scanner->tree()->pathBytes(focus) : QByteArray();
    m_filterRun.stop();
}

void ViewWindow::treeReplaced()
{
    // A new master scan (4.9): the map starts at the top of the new tree; the history and the selection belonged to
    // the old one; the filter runs again on the new tree; the place is found again as the scan reads it
    m_back.clear();
    m_forward.clear();
    m_map->setScan(m_scanner, m_scanner->tree()->root());
    if (!m_appliedFilter.isEmpty()) {
        std::vector<FilterClass> classes;
        for (const FileClass& fileClass : m_settings.fileClasses)
            classes.push_back({fileClass.description, fileClass.extensions, fileClass.executables});
        Filter filter;
        if (filter.parse(m_appliedFilter, classes))
            m_filterRun.start(*m_scanner->tree(), filter, QDateTime::currentSecsSinceEpoch());
    }
    if (!m_wantedFocus.isEmpty())
        m_findTimer.start();
    m_shownPercent = -1;
    startFilterWork();
    updateState();
    emit filteringChanged();
    emit navigationChanged();
}

bool ViewWindow::applyFilterText(const QString& text)
{
    m_filter->setText(text);
    applyFilter();
    return m_appliedFilter == text;
}

void ViewWindow::settingsChanged()
{
    m_map->settingsChanged();
    // A filter may name a file class whose extensions changed: it is read again and filters from the start
    if (!m_appliedFilter.isEmpty() && m_filterRun.isActive()) {
        std::vector<FilterClass> classes;
        for (const FileClass& fileClass : m_settings.fileClasses)
            classes.push_back({fileClass.description, fileClass.extensions, fileClass.executables});
        Filter filter;
        if (filter.parse(m_appliedFilter, classes)) {
            m_filterRun.start(*m_scanner->tree(), filter, QDateTime::currentSecsSinceEpoch());
            m_shownPercent = -1;
            startFilterWork();
            emit filteringChanged();
        } else if (m_filter->text() == m_appliedFilter) {
            // The class it names is gone: the text turns red and the last valid filter stays, as for a filter that
            // cannot be read (8.6.9)
            QPalette colours = m_filter->palette();
            colours.setColor(QPalette::Text, chrono_disk_map::themeColour(chrono_disk_map::ThemeColour::Danger));
            m_filter->setPalette(colours);
            m_filterButton->setEnabled(true);
        }
    }
    updateState();
}

void ViewWindow::findWantedFocus()
{
    const NodeIndex found = m_scanner->findFolder(m_wantedFocus);
    if (found != noNode) {
        m_findTimer.stop();
        m_wantedFocus.clear();
        if (found != m_map->focus()) {
            m_back.append(m_map->focus());
            showFocus(found, false, noNode);
        }
    } else if (!m_scanner->isRunning()) {
        // The scan is done and the place is not there any more: the view stays where it is
        m_findTimer.stop();
        m_wantedFocus.clear();
    }
}

void ViewWindow::leaveRemovedElements(bool keepPlace, bool refilterAll)
{
    const FileTree& tree = *m_scanner->tree();
    auto gone = [&tree](NodeIndex node) { return node != noNode && (tree.node(node).flags & NodeFlag::removed); };
    // A focus inside what left moves up to the folder that held it; the history forgets what is gone
    NodeIndex focus = m_map->focus();
    if (keepPlace && gone(focus)) {
        m_wantedFocus = tree.pathBytes(focus);
        m_findTimer.start();
    }
    while (gone(focus))
        focus = tree.node(focus).parent;
    m_back.removeIf(gone);
    m_forward.removeIf(gone);
    if (gone(m_map->selected()))
        m_map->setSelected(noNode);
    if (focus != m_map->focus())
        m_map->setFocusNode(focus, false);
    if (refilterAll)
        refilter();
    updateState();
    emit navigationChanged();
}

void ViewWindow::startFilterWork()
{
    if (m_filterRun.hasWork())
        m_filterTimer.start();
}

void ViewWindow::filterSome()
{
    // A few milliseconds at a time, so the program never freezes (8.3); new elements of a running scan as they come
    const bool wasFiltering = m_filterRun.isFiltering();
    m_filterRun.work(4);
    if (!m_filterRun.hasWork() && !m_scanner->isRunning())
        m_filterTimer.stop();
    if (wasFiltering && !m_filterRun.isFiltering()) {
        updateState();
        emit filteringChanged();
    } else if (m_filterRun.isFiltering() && static_cast<int>(m_filterRun.progress() * 100) != m_shownPercent) {
        updateState();
    }
}

QString ViewWindow::statusText() const
{
    if (m_filterRun.isFiltering())
        return tr("filtering %1%").arg(static_cast<int>(m_filterRun.progress() * 100));
    if (m_scanner->isSnapshot())
        return tr("Snapshot");  // "<path> - Snapshot" (13.2)
    return m_scanner->isScanning() ? tr("full scan...") : tr("Ready");
}

void ViewWindow::updateState()
{
    m_shownPercent = m_filterRun.isFiltering() ? static_cast<int>(m_filterRun.progress() * 100) : -1;
    m_status->setStatus(statusText(), m_filterRun.isFiltering() ? m_filterRun.progress() : -1);
    const FileTree* tree = m_scanner->tree();
    setWindowTitle(tree->path(m_map->focus()) + QStringLiteral(" - ") + statusText());
    m_map->refresh();
}
