#include "ui/view_window.h"

#include "core/scanner.h"
#include "ui/map_widget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// view_window.cpp 0.0.8

// --- Version history ----------------------------------------------------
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
    updateState();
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
