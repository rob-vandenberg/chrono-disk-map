#include "ui/program_restart.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_program_restart.cpp 1.0.33

// --- Version history ----------------------------------------------------
// v1.0.33: Initial release: the one restart and the factory reset (application-requirements.md 11.5 and 12.2)

using namespace chrono_disk_map;

class TestProgramRestart : public QObject
{
    Q_OBJECT

private slots:
    void an_old_copy_with_a_busy_worker_and_a_stubborn_window_ends_and_the_new_one_starts();
    void the_helper_waits_at_most_30_seconds_then_starts_the_program();
    void the_factory_reset_deletes_the_whole_settings_folder();
};

void TestProgramRestart::an_old_copy_with_a_busy_worker_and_a_stubborn_window_ends_and_the_new_one_starts()
{
    QTemporaryDir folder;
    const QString marker = folder.filePath(QStringLiteral("started"));
    QProcess old;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("RESTART_PROBE_MARKER"), marker);
    environment.insert(QStringLiteral("RESTART_PROBE_SETTINGS"), folder.filePath(QStringLiteral("probe.conf")));
    environment.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
    old.setProcessEnvironment(environment);
    old.start(QCoreApplication::applicationDirPath() + QStringLiteral("/restart_probe"), {QStringLiteral("old")});
    QVERIFY(old.waitForStarted());
    const qint64 oldNumber = old.processId();
    QVERIFY2(old.waitForFinished(10000), "the old copy did not end");
    QCOMPARE(old.exitCode(), 0);
    // The new copy writes its process number as it starts
    const auto newNumber = [&marker] {
        QFile file(marker);
        return file.open(QIODevice::ReadOnly) ? file.readAll().toLongLong() : 0;
    };
    QTRY_VERIFY_WITH_TIMEOUT(newNumber() != 0, 10000);
    QVERIFY(newNumber() != oldNumber);
}

void TestProgramRestart::the_helper_waits_at_most_30_seconds_then_starts_the_program()
{
    const QStringList arguments = linuxHelperArguments(1234, QStringLiteral("/opt/chrono-disk-map/chrono-disk-map"));
    QCOMPARE(arguments.size(), 5);
    QCOMPARE(arguments.at(0), QStringLiteral("-c"));
    QVERIFY(arguments.at(1).contains(QStringLiteral("-gt 150")));
    QVERIFY(arguments.at(1).contains(QStringLiteral("sleep 0.2")));
    QCOMPARE(arguments.at(3), QStringLiteral("1234"));
    QCOMPARE(arguments.at(4), QStringLiteral("/opt/chrono-disk-map/chrono-disk-map"));
}

void TestProgramRestart::the_factory_reset_deletes_the_whole_settings_folder()
{
    QTemporaryDir home;
    QCoreApplication::setOrganizationName(QStringLiteral("chrono-disk-map"));
    const QString folder = home.filePath(QStringLiteral("chrono-disk-map"));
    QVERIFY(QDir().mkpath(folder));
    QFile other(folder + QStringLiteral("/other.conf"));
    QVERIFY(other.open(QIODevice::WriteOnly));
    other.close();
    {
        QSettings settings(folder + QStringLiteral("/Chrono Disk Map.conf"), QSettings::IniFormat);
        settings.setValue(QStringLiteral("updates/skipped"), QStringLiteral("9.9.9"));
        settings.sync();
        deleteEverythingCreated(settings);
    }
    QVERIFY(!QDir(folder).exists());
    QVERIFY(QDir(home.path()).exists());
}

QTEST_GUILESS_MAIN(TestProgramRestart)
#include "test_program_restart.moc"
