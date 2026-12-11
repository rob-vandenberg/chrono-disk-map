#include "app/qt_arguments.h"
#include "ui/app_settings.h"
#include "ui/main_window.h"
#include "ui/view_manager.h"

#include <QApplication>
#include <QIcon>

// --- Version ------------------------------------------------------------
// main.cpp 0.2.20

// --- Version history ----------------------------------------------------
// v0.2.20: The settings can change while the program runs (Edit > Configure)
// v0.0.8: The settings are read at the start; the views open on the chosen place
// v0.0.7: The start dialog opens at the start
// v0.0.6: The main window with its menus, toolbar, view area and status bar; settings kept per user
// v0.0.1: Initial release: an empty main window; Qt is given -nograb (L-9)

int main(int argc, char* argv[])
{
    QtArguments qtArguments(argc, argv);
    QApplication application(qtArguments.count(), qtArguments.values());
    QApplication::setApplicationName(QStringLiteral("Chrono Disk Map"));
    QApplication::setApplicationVersion(QStringLiteral(CHRONO_DISK_MAP_VERSION));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/chrono-disk-map.svg")));

    QApplication::setOrganizationName(QStringLiteral("chrono-disk-map"));  // settings in ~/.config/chrono-disk-map/

    AppSettings settings = AppSettings::load();
    MainWindow window;
    ViewManager views(&window, settings);
    window.show();
    window.showStartDialogWhenPlaced();
    return application.exec();
}
