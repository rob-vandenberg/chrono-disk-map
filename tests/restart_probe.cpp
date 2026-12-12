// A small program for test_program_restart: run as "old", it keeps a worker busy and a window that refuses to
// close, asks the one restart and must end; the copy the helper starts (no argument) writes its process number to
// the file RESTART_PROBE_MARKER names and ends.
#include "ui/program_restart.h"

#include <QApplication>
#include <QCloseEvent>
#include <QFile>
#include <QSettings>
#include <QThread>
#include <QTimer>
#include <QWidget>

#include <atomic>

// --- Version ------------------------------------------------------------
// restart_probe.cpp 1.0.33

// --- Version history ----------------------------------------------------
// v1.0.33: Initial release: the old copy of application-requirements.md 11.5 item 6

namespace {

class StubbornWindow : public QWidget
{
protected:
    void closeEvent(QCloseEvent* event) override { event->ignore(); }
};

} // namespace

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);
    const QString marker = qEnvironmentVariable("RESTART_PROBE_MARKER");
    if (application.arguments().value(1) != QLatin1String("old")) {
        QFile file(marker);
        if (file.open(QIODevice::WriteOnly))
            file.write(QByteArray::number(QCoreApplication::applicationPid()));
        return 0;
    }
    std::atomic<bool> running = true;
    QThread* worker = QThread::create([&running] {
        while (running)
            QThread::msleep(10);
    });
    worker->start();
    StubbornWindow window;
    window.show();
    QTimer::singleShot(200, [] { chrono_disk_map::requestRestart(false); });
    application.exec();
    QSettings settings(qEnvironmentVariable("RESTART_PROBE_SETTINGS"), QSettings::IniFormat);
    chrono_disk_map::finishRestart(settings);
    return 1;  // never reached: finishRestart ends the process
}
