#include "core/us_english.h"
#include "core/version.h"
#include "ui/app_settings.h"
#include "ui/main_window.h"
#include "ui/update_available_dialog.h"
#include "ui/updater.h"
#include "ui/view_manager.h"
#include "ui/settings/appearance.h"
#include "ui/settings/settings_window.h"

#include <QAction>
#include <QStandardPaths>

#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_update.cpp 1.0.33

// --- Version history ----------------------------------------------------
// v1.0.33: Copied from Chrono IP Scanner 1.5.132 for Chrono Disk Map: the offer through the view manager, General
//          in the Settings window, Help > Check for updates (Q59)
// v1.5.131: The texts and buttons of application-requirements.md 11.4 and 11.7; Quarterly (changelist CO)
// v1.3.121: The masters' package names: -amd64.deb, -x86_64.rpm (changelist CH)
// v1.3.118: The package names without the system (changelist CC)
// v1.3.117: The package names with hyphens (changelist CB)
// v0.0.30: Close after the install closes only the box; Restart closes the program
// v0.0.29: Initial release

using namespace chrono_disk_map;

namespace {

// GitHub's list with one release above every version this program will have for a long time, carrying both packages.
QByteArray newerRelease(const QString& sha256)
{
    const QString file = QStringLiteral("{\"name\":\"chrono-disk-map-99.0.0-%1\",\"browser_download_url\":"
                                        "\"https://github.com/x/chrono-disk-map-99.0.0-%1\",\"digest\":\"sha256:%2\",\"size\":5}");
    return QStringLiteral("[{\"tag_name\":\"99.0.0\",\"html_url\":"
                          "\"https://github.com/rob-vandenberg/chrono-disk-map/releases/tag/99.0.0\",\"assets\":[%1,%2]}]")
        .arg(file.arg(QStringLiteral("amd64.deb"), sha256), file.arg(QStringLiteral("x86_64.rpm"), sha256))
        .toUtf8();
}

const QString someFingerprint = QStringLiteral("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef");

} // namespace

class TestUpdate : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        installUsEnglish();
        useProgramFont();
    }

    void a_newer_release_is_offered_with_download_skip_and_cancel()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        AppSettings map;
        MainWindow window;
        ViewManager views(&window, map);
        Updater updater(settings);
        views.setUpdater(&updater);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        updater.setInstallKindForTests(InstallKind::Deb);
        updater.answerForTests(newerRelease(someFingerprint), true);
        QCOMPARE(updater.state(), Updater::State::Available);
        QCOMPARE(updater.newVersion(), QStringLiteral("99.0.0"));
        auto* dialog = window.findChild<UpdateAvailableDialog*>();
        QVERIFY(dialog != nullptr);
        QTRY_VERIFY(dialog->isVisible());
        QCOMPARE(dialog->windowTitle(), QStringLiteral("Update available"));
        QVERIFY(dialog->downloadButton()->isVisible());
        QVERIFY(dialog->downloadButton()->isDefault());
        QVERIFY(dialog->skipButton()->isVisible());
        QVERIFY(!dialog->installButton()->isVisible());
        QStringList texts;
        for (const QLabel* label : dialog->findChildren<QLabel*>()) {
            texts.append(label->text());
        }
        QVERIFY(texts.join(QLatin1Char(' ')).contains(QStringLiteral("What is new in version 99.0.0")));
        // Skip this update: the automatic check never offers it again, a check by hand does.
        dialog->skipButton()->click();
        QVERIFY(!dialog->isVisible());
        updater.answerForTests(newerRelease(someFingerprint), false);
        QCOMPARE(updater.state(), Updater::State::Idle);
        updater.answerForTests(newerRelease(someFingerprint), true);
        QCOMPARE(updater.state(), Updater::State::Available);
        // Cancel: put aside until the next check.
        dialog->reject();
        QCOMPARE(updater.state(), Updater::State::Idle);
        QVERIFY(!dialog->isVisible());
    }

    void an_automatic_check_after_the_install_brings_restart_back()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        AppSettings map;
        MainWindow window;
        ViewManager views(&window, map);
        Updater updater(settings);
        views.setUpdater(&updater);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        updater.setInstallKindForTests(InstallKind::Deb);
        updater.answerForTests(newerRelease(someFingerprint), true);
        auto* dialog = window.findChild<UpdateAvailableDialog*>();
        QVERIFY(dialog);
        updater.installAnsweredForTests(true, {});
        dialog->closeButton()->click();  // Later
        QVERIFY(!dialog->isVisible());
        // What an automatic check does while the update waits for Restart (Updater::check)
        emit updater.offered(false);
        QTRY_VERIFY(dialog->isVisible());
        QCOMPARE(dialog->windowTitle(), QStringLiteral("Update complete"));
    }

    void a_changed_file_is_never_installed()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Updater updater(settings);
        updater.setInstallKindForTests(InstallKind::Deb);
        updater.answerForTests(newerRelease(someFingerprint), true);
        const QString path = folder.filePath(QStringLiteral("chrono-disk-map-99.0.0-amd64.deb"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("other");
        file.close();
        QVERIFY(Updater::fingerprintOf(path) != someFingerprint);
        updater.downloadedForTests(path);
        updater.install();
        QCOMPARE(updater.state(), Updater::State::Available);
        QVERIFY(updater.problem().contains(QStringLiteral("not installed")));
    }

    void after_the_install_close_closes_the_box_and_restart_the_program()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Updater updater(settings);
        updater.setInstallKindForTests(InstallKind::Rpm);
        updater.answerForTests(newerRelease(someFingerprint), true);
        UpdateAvailableDialog dialog(updater);
        // A refused password: the file stays, Install can be tried again.
        updater.installAnsweredForTests(false, QStringLiteral("Not authorized"));
        QCOMPARE(updater.state(), Updater::State::Downloaded);
        QVERIFY(dialog.problemLabel()->text().contains(QStringLiteral("Not authorized")));
        QVERIFY(dialog.installButton()->isEnabled());
        updater.installAnsweredForTests(true, {});
        QCOMPARE(updater.state(), Updater::State::Installed);
        QVERIFY(!dialog.restartButton()->isHidden());
        QSignalSpy quit(&updater, &Updater::quitRequested);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        // Close: only the box closes; the update stays installed, Restart still to come.
        dialog.reject();
        QVERIFY(!dialog.isVisible());
        QCOMPARE(quit.count(), 0);
        QVERIFY(!updater.restartArmedForTests());
        QCOMPARE(updater.state(), Updater::State::Installed);
        dialog.show();
        dialog.restartButton()->click();
        QCOMPARE(quit.count(), 1);
        QVERIFY(updater.restartArmedForTests());
    }

    void the_sequence_has_the_titles_and_buttons_of_the_requirements()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Updater updater(settings);
        updater.setInstallKindForTests(InstallKind::Rpm);
        updater.answerForTests(newerRelease(someFingerprint), true);
        UpdateAvailableDialog dialog(updater);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        // The offer: Skip This Update, Update and Close; no text names the program.
        QCOMPARE(dialog.skipButton()->text(), QStringLiteral("Skip This Update"));
        QCOMPARE(dialog.downloadButton()->text(), QStringLiteral("Update"));
        QCOMPARE(dialog.closeButton()->text(), QStringLiteral("Close"));
        QVERIFY(dialog.skipButton()->x() < dialog.downloadButton()->x());
        QVERIFY(dialog.downloadButton()->x() < dialog.closeButton()->x());
        QCOMPARE(updater.message(), QStringLiteral("Version 99.0.0 is available. You have version %1.").arg(programVersion()));
        // Downloaded: Install and Close.
        updater.downloadedForTests(folder.filePath(QStringLiteral("file")));
        QCOMPARE(dialog.windowTitle(), QStringLiteral("Update downloaded"));
        QVERIFY(dialog.installButton()->isVisible());
        QCOMPARE(dialog.closeButton()->text(), QStringLiteral("Close"));
        // Cancel accepted by the installer: the box closes, Installation cancelled says so with only Close.
        QString title;
        QString text;
        QTimer::singleShot(0, [&title, &text] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            QVERIFY(box != nullptr);
            title = box->windowTitle();
            text = box->text();
            QCOMPARE(box->buttons().size(), 1);
            box->button(QMessageBox::Close)->click();
        });
        updater.cancelAnsweredForTests();
        QCOMPARE(title, QStringLiteral("Installation cancelled"));
        QCOMPARE(text, QStringLiteral("The installation has been cancelled.\nThe update has not been installed."));
        QVERIFY(!dialog.isVisible());
        // Installed: Update complete, Restart the default and Later, which closes only the box.
        updater.installAnsweredForTests(true, {});
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        QCOMPARE(dialog.windowTitle(), QStringLiteral("Update complete"));
        QCOMPARE(updater.message(), QStringLiteral("Version 99.0.0 has been installed.\nRestart to use the new version."));
        QVERIFY(dialog.restartButton()->isDefault());
        QCOMPARE(dialog.closeButton()->text(), QStringLiteral("Later"));
        dialog.closeButton()->click();
        QVERIFY(!dialog.isVisible());
        // An automatic check later brings it back.
        QSignalSpy offered(&updater, &Updater::offered);
        updater.checkNow();
        QCOMPARE(offered.count(), 1);
    }

    void the_install_is_known_from_the_package_folder_only()
    {
        const QString packaged = QStringLiteral("/opt/chrono-disk-map");
        QCOMPARE(Updater::installKindFrom(packaged, true, false), InstallKind::Deb);
        QCOMPARE(Updater::installKindFrom(packaged, false, true), InstallKind::Rpm);
        QCOMPARE(Updater::installKindFrom(packaged, false, false), InstallKind::None);
        QCOMPARE(Updater::installKindFrom(QStringLiteral("/home/someone/build/src/app"), true, false), InstallKind::None);
    }

    void settings_general_has_check_for_updates_daily_by_default()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        Appearance appearance(settings, Theme::Light);
        Updater updater(settings);
        SettingsWindow window(settings, appearance, AppSettings(), &updater);
        auto* choice = window.findChild<QComboBox*>(QStringLiteral("updates"));
        QVERIFY(choice);
        QStringList values;
        for (int index = 0; index < choice->count(); ++index) {
            values.append(choice->itemText(index));
        }
        QCOMPARE(values, QStringList({"Daily", "Weekly", "Monthly", "Quarterly", "Never"}));
        QCOMPARE(choice->currentText(), QStringLiteral("Daily"));
        choice->setCurrentIndex(3);
        QVERIFY(window.apply());
        QCOMPARE(settings.value(update_settings::frequency).toInt(), static_cast<int>(CheckFrequency::Quarterly));
        choice->setCurrentIndex(4);
        QVERIFY(window.apply());
        QCOMPARE(settings.value(update_settings::frequency).toInt(), static_cast<int>(CheckFrequency::Never));
        // Check Now answers beside itself: this copy runs from the build folder, so it cannot update itself (text 6)
        window.findChild<QPushButton*>(QStringLiteral("checkNow"))->click();
        QTRY_COMPARE(updater.state(), Updater::State::NotInstalled);
        QCOMPARE(window.findChild<QLabel*>(QStringLiteral("updateAnswer"))->text(),
                 QStringLiteral("This copy was not installed from a package, so it cannot update itself. It is version %1.")
                     .arg(programVersion()));
    }

    void help_check_for_updates_checks_by_hand_as_check_for_update_does()
    {
        QTemporaryDir folder;
        QSettings settings(folder.filePath(QStringLiteral("test.conf")), QSettings::IniFormat);
        AppSettings map;
        MainWindow window;
        ViewManager views(&window, map);
        Updater updater(settings);
        views.setUpdater(&updater);
        window.checkForUpdatesAction->trigger();
        QTRY_COMPARE(updater.state(), Updater::State::NotInstalled);
    }
};

QTEST_MAIN(TestUpdate)
#include "test_update.moc"
