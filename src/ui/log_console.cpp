#include "ui/log_console.h"

#include <QAction>
#include <QIcon>
#include <QPlainTextEdit>
#include <QTextDocument>
#include <QTime>
#include <QToolBar>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// log_console.cpp 0.3.25

// --- Version history ----------------------------------------------------
// v0.3.25: Every icon is drawn by us, none taken from the desktop's theme
// v0.3.23: The console never opens by itself; it tells how many lines it holds
// v0.2.17: Initial release

LogConsole::LogConsole(QWidget* parent)
    : QWidget(parent, Qt::Tool)
{
    setWindowTitle(QStringLiteral("Chrono Disk Map Log Console"));
    setObjectName(QStringLiteral("logConsole"));
    auto* bar = new QToolBar(this);
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    trashAction = bar->addAction(QIcon(QStringLiteral(":/icon-trash.svg")), QStringLiteral("Trash log"));
    trashAction->setToolTip(QStringLiteral("Trash log"));
    dismissAction = bar->addAction(QIcon(QStringLiteral(":/icon-dismiss.svg")), QStringLiteral("Dismiss console"));
    dismissAction->setToolTip(QStringLiteral("Dismiss console"));
    m_text = new QPlainTextEdit(this);
    m_text->setReadOnly(true);
    m_text->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_text->setMaximumBlockCount(10000);  // the oldest lines go first, so a busy disk never fills the memory
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(bar);
    layout->addWidget(m_text, 1);
    resize(640, 280);
    connect(trashAction, &QAction::triggered, this, [this] {
        m_text->clear();
        emit lineCountChanged(0);
    });
    connect(dismissAction, &QAction::triggered, this, &QWidget::close);
}

void LogConsole::addLine(const QString& text)
{
    m_text->appendPlainText(QTime::currentTime().toString(QStringLiteral("HH:mm:ss")) + QStringLiteral("  ") + text);
    emit lineCountChanged(lineCount());
}

int LogConsole::lineCount() const
{
    return m_text->document()->isEmpty() ? 0 : m_text->blockCount();
}

QStringList LogConsole::lines() const
{
    const QString all = m_text->toPlainText();
    return all.isEmpty() ? QStringList() : all.split(QLatin1Char('\n'));
}
