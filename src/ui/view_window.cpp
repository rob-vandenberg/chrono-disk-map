#include "ui/view_window.h"

#include "core/scanner.h"
#include "ui/app_settings.h"
#include "ui/map_widget.h"
#include "ui/status_progress.h"

#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// view_window.cpp 0.1.13

// --- Version history ----------------------------------------------------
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
