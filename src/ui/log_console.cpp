#include "ui/log_console.h"
#include "window_place.h"
#include "ui/settings/program_scale.h"
#include "ui/settings/scaled_sizes.h"
#include "ui/language_switch.h"

#include <QAction>
#include <QIcon>
#include <QPlainTextEdit>
#include <QTextDocument>
#include <QTime>
#include <QToolBar>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// log_console.cpp 1.0.42

// --- Version history ----------------------------------------------------
// v1.0.42: Its size and place kept between runs (2.3)
// v1.0.30: Every size at 100%, scaled with the UI scaling (application-requirements.md 10)
// v1.0.29: The window's words through tr(), set again on a change of language; the lines stay as written
// v0.3.25: Every icon is drawn by us, none taken from the desktop's theme
// v0.3.23: The console never opens by itself; it tells how many lines it holds
// v0.2.17: Initial release

LogConsole::LogConsole(QWidget* parent)
    : QWidget(parent, Qt::Tool)
{

    setObjectName(QStringLiteral("logConsole"));
    auto* bar = new QToolBar(this);
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    trashAction = bar->addAction(QIcon(QStringLiteral(":/icon-trash.svg")), QString());
    dismissAction = bar->addAction(QIcon(QStringLiteral(":/icon-dismiss.svg")), QString());
    // The words of the window in the language in use, and again when it changes; the lines are data and stay as
    // they were written (application-requirements.md 8.3 item 2)
    chrono_disk_map::showTranslated(this, [this] {
        setWindowTitle(tr("Chrono Disk Map Log Console"));
        trashAction->setText(tr("Trash log"));
        trashAction->setToolTip(tr("Trash log"));
        dismissAction->setText(tr("Dismiss console"));
        dismissAction->setToolTip(tr("Dismiss console"));
    });
    m_text = new QPlainTextEdit(this);
    m_text->setReadOnly(true);
    m_text->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_text->setMaximumBlockCount(10000);  // the oldest lines go first, so a busy disk never fills the memory
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(bar);
    layout->addWidget(m_text, 1);
    chrono_disk_map::setScaledWindowSize(this, QSize(640, 280));  // its size at 100%, kept and scaled (10.5 item 8)
    // Its size and place kept between runs; the first time centred on the main window (2.3)
    new chrono_disk_map::WindowPlace(this, QStringLiteral("log-console"));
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
