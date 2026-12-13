#include "app/qt_arguments.h"
#include "app/single_instance.h"
#include "core/command_line.h"
#include "core/us_english.h"
#include "ui/app_settings.h"
#include "ui/command_runner.h"
#include "ui/main_window.h"
#include "ui/program_restart.h"
#include "ui/c_message_box.h"
#include "ui/updater.h"
#include "ui/view_manager.h"
#include "ui/settings/appearance.h"
#include "ui/settings/program_scale.h"
#include "ui/window_spacing.h"

#include <QApplication>
#include <QIcon>
#include <QSettings>
#include <QStyle>
#include <cstdio>

// --- Version ------------------------------------------------------------
// main.cpp 1.0.44

// --- Version history ----------------------------------------------------
// v1.0.44: A start without commands goes to the copy already running (17)
// v1.0.40: CMessageBox told the program's scaling and icons at start; Qt's own message boxes still spaced
// v1.0.33: The Updater and the one restart after the event loop
// v1.0.31: The theme and scale handed to the Settings window
// v1.0.30: Qt's message boxes spaced and scaled
// v1.0.29: The US English translator with the plural forms, before the first window
// v1.0.28: Noto Sans 10pt and the program's own theme before the first window; --dark and --light
// v0.2.21: The command line: scan, load, filter, export, autoclose
// v0.2.20: The settings can change while the program runs (Edit > Configure)
// v0.0.8: The settings are read at the start; the views open on the chosen place
// v0.0.7: The start dialog opens at the start
// v0.0.6: The main window with its menus, toolbar, view area and status bar; settings kept per user
// v0.0.1: Initial release: an empty main window; Qt is given -nograb (L-9)

int main(int argc, char* argv[])
{
    QtArguments qtArguments(argc, argv);
    // Qt's own file dialogs and colour picker everywhere, so they show the program's colours (9.2 item 6)
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication application(qtArguments.count(), qtArguments.values());
    QApplication::setApplicationName(QStringLiteral("Chrono Disk Map"));
    QApplication::setApplicationVersion(QStringLiteral(CHRONO_DISK_MAP_VERSION));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/chrono-disk-map.svg")));

    QApplication::setOrganizationName(QStringLiteral("chrono-disk-map"));  // settings in ~/.config/chrono-disk-map/
    chrono_disk_map::useProgramFont();
    // The program's message boxes (CMessageBox, application-requirements.md 2.1) scale with the program and show its
    // own icons, from the style, in the theme in use
    CMessageBox::setScaling([](int pixelsAtFullSize) { return chrono_disk_map::scaledSize(pixelsAtFullSize); });
    CMessageBox::setIcons([](CMessageBox::Icon icon) {
        const QStyle::StandardPixmap pixmap = icon == CMessageBox::Information ? QStyle::SP_MessageBoxInformation
                                            : icon == CMessageBox::Warning     ? QStyle::SP_MessageBoxWarning
                                            : icon == CMessageBox::Critical    ? QStyle::SP_MessageBoxCritical
                                                                               : QStyle::SP_MessageBoxQuestion;
        return QApplication::style()->standardIcon(pixmap);
    });
    // The message boxes Qt's own dialogs still show keep the spacing standard and scale with the program
    chrono_disk_map::spaceMessageBoxes();
    installUsEnglish();

    // The program's own commands come from its original arguments, never from what Qt was given (L-9)
    QStringList arguments;
    for (int index = 1; index < argc; ++index)
        arguments << QString::fromLocal8Bit(argv[index]);
    // The theme, before the first window: --dark or --light chooses it for this run only, and is no command (9.3.8)
    QSettings store;
    chrono_disk_map::Appearance appearance(store, chrono_disk_map::themeAsked(arguments));
    arguments = chrono_disk_map::withoutThemeOptions(arguments);
    std::vector<Command> commands;
    QString error;
    const bool readable = parseCommandLine(arguments, commands, &error);

    if (!readable && arguments.contains(QStringLiteral("autoclose"), Qt::CaseInsensitive)) {
        // A run meant to close itself ends at once with the reason on the terminal: nobody may be there to read a box
        std::fprintf(stderr, "The command line cannot be read. %s\n", error.toLocal8Bit().constData());
        return 1;
    }
    // A start without commands goes to the copy that is already running, which comes to the front, and ends here
    // (application-requirements.md 17); a start with commands runs on its own. Root counts apart (R-24).
    SingleInstance single(QStringLiteral("chrono-disk-map"));
    if (arguments.isEmpty() && single.handOverToRunning())
        return 0;
    AppSettings settings = AppSettings::load();
    MainWindow window;
    QObject::connect(&single, &SingleInstance::showRequested, &window, [&window] {
        if (window.isMinimized())
            window.showNormal();
        window.raise();
        window.activateWindow();
    });
    ViewManager views(&window, settings);
    views.setAppearance(&store, &appearance);
    // The update check (application-requirements.md 11): by itself as General says, and by hand
    chrono_disk_map::Updater updater(store);
    views.setUpdater(&updater);
    updater.startAutomaticChecks();
    CommandRunner runner(&window, &views);
    QObject::connect(&runner, &CommandRunner::finished, &application, [](int exitCode) { QApplication::exit(exitCode); });
    window.show();
    if (!readable) {
        // Nothing of a command line that cannot be read is run; the program starts as without one (15.4)
        CMessageBox::warning(&window, QStringLiteral("Chrono Disk Map"),
                             QCoreApplication::translate("main", "The command line cannot be read.\n%1").arg(error));
        commands.clear();
    }
    if (!runner.run(commands) && !runner.isWaiting())
        window.showStartDialogWhenPlaced();
    const int exitCode = application.exec();
    // A Restart (after an update) or a factory reset asked for: done here, after the event loop, and the process ends
    chrono_disk_map::finishRestart(store);
    return exitCode;
}
