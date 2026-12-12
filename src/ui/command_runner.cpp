#include "ui/command_runner.h"

#include "core/export_configurations.h"
#include "core/scanner.h"
#include "core/snapshot.h"
#include "ui/log_console.h"
#include "ui/main_window.h"
#include "ui/map_widget.h"
#include "ui/view_manager.h"
#include "ui/view_window.h"

#include <QApplication>
#include <QDateTime>
#include <QEvent>
#include <QFileInfo>
#include <QSaveFile>
#include <algorithm>
#include <cstdio>

// --- Version ------------------------------------------------------------
// command_runner.cpp 0.3.23

// --- Version history ----------------------------------------------------
// v0.3.23: The log never opens by itself
// v0.2.22: Autoclose waits until every scan and filter of the command line has finished
// v0.2.21: Initial release

namespace {
constexpr int checkIntervalMilliseconds = 50;
constexpr int exportBudgetMilliseconds = 30;
}  // namespace

CommandRunner::CommandRunner(MainWindow* window, ViewManager* views, QObject* parent)
    : QObject(parent), m_window(window), m_views(views)
{
    m_timer.setInterval(checkIntervalMilliseconds);
    connect(&m_timer, &QTimer::timeout, this, &CommandRunner::check);
}

CommandRunner::~CommandRunner()
{
    qApp->removeEventFilter(this);
}

bool CommandRunner::run(const std::vector<Command>& commands)
{
    // With autoclose nobody may be there to click a message away (15.4.5)
    m_views->setUnattended(std::any_of(commands.begin(), commands.end(),
                                       [](const Command& command) { return command.kind == Command::Kind::autoclose; }));
    QList<QPointer<ViewWindow>> last;  // the views of the scan or load just before
    QList<ViewWindow*> unfiltered;     // views whose filter could not be read: their export would show too much
    bool opened = false;
    for (const Command& command : commands) {
        switch (command.kind) {
        case Command::Kind::scan:
        case Command::Kind::load:
            last.clear();
            for (const QString& typed : command.values) {
                // A path typed relative to the folder the program was started in ("scan .")
                const QString path = QFileInfo(typed).absoluteFilePath();
                ViewWindow* view = command.kind == Command::Kind::scan ? m_views->openView(path) : m_views->openSnapshot(path);
                if (view) {
                    last << view;
                    m_opened << view;
                }
                else
                    ++m_failures;  // the view manager told the person why
            }
            opened = opened || !last.isEmpty();
            break;
        case Command::Kind::filter:
            for (const QPointer<ViewWindow>& view : std::as_const(last)) {
                if (view && !view->applyFilterText(command.values.first())) {
                    fail(QStringLiteral("The filter \"%1\" cannot be read.").arg(command.values.first()));
                    unfiltered << view.data();
                }
            }
            break;
        case Command::Kind::exportTo: {
            // One file: the view of the last path of the scan or load before it
            if (last.isEmpty() || !last.last())
                break;
            if (unfiltered.contains(last.last().data())) {
                fail(QStringLiteral("\"%1\" was not written: its filter cannot be read.").arg(command.values.at(1)));
                break;
            }
            auto pending = std::make_unique<PendingExport>();
            pending->view = last.last();
            pending->configuration = command.values.at(0);
            pending->file = command.values.at(1);
            m_exports.push_back(std::move(pending));
            break;
        }
        case Command::Kind::autoclose:
            m_autoclose = true;
            break;
        }
    }
    if (isWaiting()) {
        qApp->installEventFilter(this);
        m_timer.start();
    }
    return opened;
}

bool CommandRunner::eventFilter(QObject* watched, QEvent* event)
{
    // The person takes over: what was waiting is cancelled (15.4.4, 15.4.5)
    const QEvent::Type type = event->type();
    if (event->spontaneous()
        && (type == QEvent::MouseButtonPress || type == QEvent::KeyPress || type == QEvent::Wheel)) {
        cancel();
    }
    return QObject::eventFilter(watched, event);
}

void CommandRunner::cancel()
{
    if (!isWaiting())
        return;
    for (const auto& pending : m_exports)
        if (pending->output)
            pending->output->cancelWriting();
    if (!m_exports.empty())
        m_window->logConsole()->addLine(QStringLiteral("The automatic export was cancelled."));
    m_exports.clear();
    m_autoclose = false;
    m_timer.stop();
    qApp->removeEventFilter(this);
}

void CommandRunner::fail(const QString& text)
{
    ++m_failures;
    std::fprintf(stderr, "%s\n", text.toLocal8Bit().constData());
    m_window->logConsole()->addLine(text);
}

void CommandRunner::check()
{
    for (auto pending = m_exports.begin(); pending != m_exports.end();) {
        if (exportSome(**pending))
            pending = m_exports.erase(pending);
        else
            ++pending;
    }
    if (!m_exports.empty())
        return;
    // Autoclose without an export still waits for the scans and filters to finish (the owner, Q16)
    if (m_autoclose && std::any_of(m_opened.cbegin(), m_opened.cend(), [](const QPointer<ViewWindow>& view) {
            return view && (view->scanner()->isScanning() || view->isFiltering());
        }))
        return;
    m_timer.stop();
    qApp->removeEventFilter(this);
    if (m_autoclose) {
        m_autoclose = false;
        emit finished(m_failures > 0 ? 1 : 0);
    }
}

bool CommandRunner::exportSome(PendingExport& pending)
{
    if (!pending.view) {
        fail(QStringLiteral("The view to export to \"%1\" was closed.").arg(pending.file));
        return true;
    }
    ViewWindow* view = pending.view;
    // When the scan has finished and the filter has gone through the tree (15.4.4)
    if (view->scanner()->isScanning() || view->isFiltering())
        return false;
    if (!pending.generator) {
        const std::vector<ExportConfiguration> configurations = loadExportConfigurations();
        const auto found = std::find_if(configurations.begin(), configurations.end(),
                                        [&pending](const ExportConfiguration& known) { return known.name == pending.configuration; });
        if (found == configurations.end()) {
            fail(QStringLiteral("There is no export configuration \"%1\".").arg(pending.configuration));
            return true;
        }
        const FileTree& tree = *view->scanner()->tree();
        if (found->binary) {
            QString error;
            if (!writeSnapshot(pending.file, tree, view->map()->focus(), &error))
                fail(QStringLiteral("\"%1\" could not be written: %2").arg(pending.file, error));
            else
                m_window->logConsole()->addLine(QStringLiteral("Exported to \"%1\".").arg(pending.file));
            return true;
        }
        pending.output = std::make_unique<QSaveFile>(pending.file);
        if (!pending.output->open(QIODevice::WriteOnly)) {
            fail(QStringLiteral("\"%1\" could not be written: %2").arg(pending.file, pending.output->errorString()));
            return true;
        }
        pending.generator = std::make_unique<ExportGenerator>(tree, view->map()->focus(), &view->filterRun(), *found,
                                                              QDateTime::currentSecsSinceEpoch());
    }
    QString part;
    const bool done = pending.generator->write(part, exportBudgetMilliseconds);
    if (pending.output->write(part.toUtf8()) < 0 || (done && !pending.output->commit())) {
        const QString reason = pending.output->errorString();
        pending.output->cancelWriting();
        fail(QStringLiteral("\"%1\" could not be written: %2").arg(pending.file, reason));
        return true;
    }
    if (done)
        m_window->logConsole()->addLine(QStringLiteral("Exported to \"%1\".").arg(pending.file));
    return done;
}
