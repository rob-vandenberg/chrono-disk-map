#include "app/qt_arguments.h"

#include <QApplication>
#include <QIcon>
#include <QMainWindow>

// --- Version ------------------------------------------------------------
// main.cpp 0.0.1

// --- Version history ----------------------------------------------------
// v0.0.1: Initial release: an empty main window; Qt is given -nograb (L-9)

int main(int argc, char* argv[])
{
    QtArguments qtArguments(argc, argv);
    QApplication application(qtArguments.count(), qtArguments.values());
    QApplication::setApplicationName(QStringLiteral("Chrono Disk Map"));
    QApplication::setApplicationVersion(QStringLiteral(CHRONO_DISK_MAP_VERSION));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/chrono-disk-map.svg")));

    QMainWindow window;
    window.setWindowTitle(QStringLiteral("Chrono Disk Map"));
    window.resize(1000, 700);
    window.show();
    return application.exec();
}
