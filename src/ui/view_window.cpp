#include "ui/view_window.h"

#include "core/scanner.h"
#include "core/size_text.h"
#include "ui/app_settings.h"
#include "ui/map_widget.h"
#include "ui/status_progress.h"

#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QFile>
#include <QFileInfo>
#include <QMenu>
#include <QMessageBox>
#include <QUrl>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// view_window.cpp 0.1.15

// --- Version history ----------------------------------------------------
// v0.1.15: Keeping the place by its path through a new master scan or a scan of the view
// v0.1.14: The right-click menu, Move to Trash, the colour tags
// v0.1.13: The filter: applying it in portions, its progress, a filter that cannot be read in red
// v0.0.10: The colour style and the free and unknown space of the view
// v0.0.9: Navigation: zoom in, Back, Forward, Upper level, Home; the detail level
// v0.0.8: Initial release

ViewWindow::ViewWindow(const AppSettings& settings, Scanner* scanner, NodeIndex focus, QWidget* parent)
    : QWidget(parent), m_scanner(scanner), m_settings(settings)
{
    auto* filterLabel = new QLabel(QStringLiteral("Filter"), this);
    m_filter = new QLineEdit(this);
    m_filter->setToolTip(QStringLiteral("Look at \"Help/Filtering help\" to learn how to filter"));
    m_filterButton = new QPushButton(QStringLiteral("Filter"), this);
    m_filterButton->setEnabled(false);  // until the text differs from the applied filter (8.1)
    m_status = new StatusProgress(this);
    // Wide enough for its longest text in the desktop's font
    m_status->setFixedWidth(m_status->fontMetrics().horizontalAdvance(QStringLiteral("filtering 100%")) + 12);
    m_status->setAlignment(Qt::AlignCenter);
    auto* row = new QHBoxLayout;
    row->setContentsMargins(2, 1, 2, 1);
    row->setSpacing(4);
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
    connect(scanner, &Scanner::tagsChanged, this, &ViewWindow::tagsChanged);
    connect(scanner, &Scanner::aboutToReplaceTree, this, &ViewWindow::aboutToReplaceTree);
    connect(scanner, &Scanner::treeReplaced, this, &ViewWindow::treeReplaced);
    connect(scanner, &Scanner::rescanStarted, this, [this] { leaveRemovedElements(true); });
    m_findTimer.setInterval(100);
    connect(&m_findTimer, &QTimer::timeout, this, &ViewWindow::findWantedFocus);
    updateState();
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
    m_map->setDetailLevel(m_map->detailLevel() + 1);
    emit navigationChanged();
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
        colours.setColor(QPalette::Text, Qt::red);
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
        QMessageBox::information(this, QStringLiteral("Tag Consistency Check"),
                                 QStringLiteral("Please wait the end of filtering process"));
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
    const FileTree& tree = *m_scanner->tree();
    const QString path = tree.path(node);
    QMenu menu(this);
    menu.addAction(QStringLiteral("Open"), this,
                   [path] { QDesktopServices::openUrl(QUrl::fromLocalFile(path)); });
    menu.addAction(QStringLiteral("Open containing folder"), this, [path] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
    });
    menu.addAction(QStringLiteral("Copy path"), this, [path] { QApplication::clipboard()->setText(path); });
    if (tree.node(node).isFolder()) {
        menu.addSeparator();
        QAction* zoom = menu.addAction(QStringLiteral("Zoom in"), this, [this, node] { zoomInto(node); });
        zoom->setEnabled(node != m_map->focus());
    }
    menu.addSeparator();
    QAction* trash = menu.addAction(QStringLiteral("Move to Trash"), this, [this, node] { moveToTrash(node); });
    trash->setEnabled(node != tree.root());  // the place of the scan itself stays
    menu.addSeparator();
    const char* colours[] = {"Red", "Yellow", "Green", "Blue"};
    const int current = tree.node(node).tag();
    for (int tag = 1; tag <= 4; ++tag) {
        QAction* action = menu.addAction(QLatin1String(colours[tag - 1]), this,
                                         [this, node, tag] { m_scanner->setTag(node, tag); });
        action->setCheckable(true);
        action->setChecked(current == tag);
    }
    QAction* untag = menu.addAction(QStringLiteral("Remove tag"), this, [this, node] { m_scanner->setTag(node, 0); });
    untag->setEnabled(current != 0);
    menu.exec(globalPosition);
}

void ViewWindow::moveToTrash(NodeIndex node)
{
    const FileTree& tree = *m_scanner->tree();
    if (node == tree.root() || tree.node(node).flags & NodeFlag::removed)
        return;
    const QString path = tree.path(node);
    const QString name = tree.name(node);
    // The confirmation names the element and its whole size, also under a filter (6.5)
    const QMessageBox::StandardButton answer = QMessageBox::question(
        this, QStringLiteral("Move to Trash"),
        QStringLiteral("Move \"%1\" (%2) to the Trash?").arg(name, sizeText(tree.node(node).diskSize)),
        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
    if (answer != QMessageBox::Yes)
        return;
    if (!QFile::moveToTrash(path)) {
        QMessageBox::warning(this, QStringLiteral("Move to Trash"),
                             QStringLiteral("\"%1\" could not be moved to the Trash. Nothing was changed.").arg(path));
        return;
    }
    m_scanner->removeElement(node);
}

void ViewWindow::elementRemoved(NodeIndex index)
{
    Q_UNUSED(index);
    leaveRemovedElements(false);  // it went to the Trash: its place does not come back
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

void ViewWindow::leaveRemovedElements(bool keepPlace)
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
        return QStringLiteral("filtering %1%").arg(static_cast<int>(m_filterRun.progress() * 100));
    return m_scanner->isRunning() ? QStringLiteral("full scan...") : QStringLiteral("Ready");
}

void ViewWindow::updateState()
{
    m_shownPercent = m_filterRun.isFiltering() ? static_cast<int>(m_filterRun.progress() * 100) : -1;
    m_status->setStatus(statusText(), m_filterRun.isFiltering() ? m_filterRun.progress() : -1);
    const FileTree* tree = m_scanner->tree();
    setWindowTitle(tree->path(m_map->focus()) + QStringLiteral(" - ") + statusText());
    m_map->refresh();
}
