#include "ui/view_window.h"

#include "core/scanner.h"
#include "ui/map_widget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// view_window.cpp 0.0.10

// --- Version history ----------------------------------------------------
// v0.0.10: The colour style and the free and unknown space of the view
// v0.0.9: Navigation: zoom in, Back, Forward, Upper level, Home; the detail level
// v0.0.8: Initial release

ViewWindow::ViewWindow(const AppSettings& settings, Scanner* scanner, NodeIndex focus, QWidget* parent)
    : QWidget(parent), m_scanner(scanner)
{
    auto* filterLabel = new QLabel(QStringLiteral("Filter"), this);
    m_filter = new QLineEdit(this);
    m_filter->setToolTip(QStringLiteral("Look at \"Help/Filtering help\" to learn how to filter"));
    m_filterButton = new QPushButton(QStringLiteral("Filter"), this);
    m_filterButton->setEnabled(false);  // the filter itself comes with step 10 of ROADMAP.md
    m_status = new QLabel(this);
    m_status->setFixedWidth(70);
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
    connect(scanner, &Scanner::finished, this, &ViewWindow::updateState);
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

QString ViewWindow::statusText() const
{
    return m_scanner->isRunning() ? QStringLiteral("full scan...") : QStringLiteral("Ready");
}

void ViewWindow::updateState()
{
    m_status->setText(statusText());
    const FileTree* tree = m_scanner->tree();
    setWindowTitle(tree->path(m_map->focus()) + QStringLiteral(" - ") + statusText());
    m_map->refresh();
}
