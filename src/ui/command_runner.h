#pragma once

#include "core/command_line.h"
#include "core/export_template.h"

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// command_runner.h 0.2.22

// --- Version history ----------------------------------------------------
// v0.2.22: Autoclose waits until every scan and filter of the command line has finished
// v0.2.21: Initial release

class MainWindow;
class QSaveFile;
class ViewManager;
class ViewWindow;

// Runs the commands of the command line (SPECIFICATION.md 15.4): opens the views of scan and load, applies the filters,
// exports each view once its scan has finished, and quits after the exports with autoclose. Anything the person does
// with the mouse or the keyboard cancels the exports still waiting and the autoclose.
class CommandRunner : public QObject
{
    Q_OBJECT

public:
    CommandRunner(MainWindow* window, ViewManager* views, QObject* parent = nullptr);
    ~CommandRunner() override;

    // Opens what the commands ask for; returns whether any view opened
    bool run(const std::vector<Command>& commands);
    bool isWaiting() const { return !m_exports.empty() || m_autoclose; }
    // An export or a filter that failed: the program ends with exit code 1 after autoclose
    int failures() const { return m_failures; }

signals:
    // Every export is done (or cancelled), and autoclose was asked: the program may quit
    void finished(int exitCode);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct PendingExport
    {
        QPointer<ViewWindow> view;
        QString configuration;
        QString file;
        std::unique_ptr<ExportGenerator> generator;
        std::unique_ptr<QSaveFile> output;
    };

    void check();
    bool exportSome(PendingExport& pending);
    void fail(const QString& text);
    void cancel();

    MainWindow* m_window;
    ViewManager* m_views;
    std::vector<std::unique_ptr<PendingExport>> m_exports;
    bool m_autoclose = false;
    QList<QPointer<ViewWindow>> m_opened;  // every view the command line opened
    int m_failures = 0;
    QTimer m_timer;
};
