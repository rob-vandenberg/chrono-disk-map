#include "core/command_line.h"
#include "core/scanner.h"
#include "ui/app_settings.h"
#include "ui/command_runner.h"
#include "ui/log_console.h"
#include "ui/main_window.h"
#include "ui/map_widget.h"
#include "ui/view_manager.h"
#include "ui/view_window.h"

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QtTest/qtestspontaneevent.h>

// --- Version ------------------------------------------------------------
// test_command_runner.cpp 0.2.22

// --- Version history ----------------------------------------------------
// v0.2.22: Autoclose without an export waits for the scan
// v0.2.21: Initial release

// Running the command line (SPECIFICATION.md 15.4): views, filter, export when the scan is done, autoclose, and the
// person taking over
class TestCommandRunner : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void scan_filter_export_and_autoclose();
    void an_unknown_configuration_fails_and_still_closes();
    void the_person_taking_over_cancels_what_waits();
    void autoclose_without_an_export_waits_for_the_scan();

private:
    static void makePlace(const QTemporaryDir& place);
    static std::vector<Command> commands(const QStringList& arguments);
    AppSettings m_settings;
};

void TestCommandRunner::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QSettings().remove(QStringLiteral("exportConfigurations"));
}

void TestCommandRunner::makePlace(const QTemporaryDir& place)
{
    QDir(place.path()).mkpath(QStringLiteral("sub"));
    for (const auto& [name, size] : {std::pair{"big.iso", 3000000}, std::pair{"sub/small.txt", 1000}}) {
        QFile file(place.filePath(QLatin1String(name)));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QByteArray(size, 'x'));
    }
}

std::vector<Command> TestCommandRunner::commands(const QStringList& arguments)
{
    std::vector<Command> read;
    QString error;
    if (!parseCommandLine(arguments, read, &error))
        qWarning() << error;
    return read;
}

void TestCommandRunner::scan_filter_export_and_autoclose()
{
    QTemporaryDir place;
    makePlace(place);
    QTemporaryDir out;
    const QString file = out.filePath(QStringLiteral("big-files.txt"));
    MainWindow window;
    ViewManager views(&window, m_settings);
    CommandRunner runner(&window, &views);
    QSignalSpy finished(&runner, &CommandRunner::finished);
    QVERIFY(runner.run(commands({QStringLiteral("scan"), place.path(), QStringLiteral("filter"), QStringLiteral(">1mb"),
                                 QStringLiteral("export"), QStringLiteral("Simple file list"), file,
                                 QStringLiteral("autoclose")})));
    QVERIFY(finished.wait(10000));
    QCOMPARE(finished.first().first().toInt(), 0);
    QFile written(file);
    QVERIFY(written.open(QIODevice::ReadOnly));
    QCOMPARE(QString::fromUtf8(written.readAll()), place.filePath(QStringLiteral("big.iso")) + QLatin1Char('\n'));
    QCOMPARE(views.activeView()->appliedFilter(), QStringLiteral(">1mb"));
    // A relative path is taken from the folder the program was started in
    const QString before = QDir::currentPath();
    QDir::setCurrent(place.path());
    CommandRunner relative(&window, &views);
    QVERIFY(relative.run(commands({QStringLiteral("scan"), QStringLiteral("sub")})));
    QDir::setCurrent(before);
    // "sub" lies inside the scan already open: the new view shows it, by its full path
    const FileTree& tree = *views.activeView()->scanner()->tree();
    QCOMPARE(tree.nameBytes(views.activeView()->map()->focus()), QByteArray("sub"));
    QCOMPARE(tree.nameBytes(tree.root()), QFile::encodeName(place.path()));
}

void TestCommandRunner::an_unknown_configuration_fails_and_still_closes()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    CommandRunner runner(&window, &views);
    QSignalSpy finished(&runner, &CommandRunner::finished);
    runner.run(commands({QStringLiteral("scan"), place.path(), QStringLiteral("export"), QStringLiteral("simple file list"),
                         place.filePath(QStringLiteral("x.txt")), QStringLiteral("autoclose")}));
    QVERIFY(finished.wait(10000));
    QCOMPARE(finished.first().first().toInt(), 1);  // the names are case-sensitive
    QVERIFY(!QFile::exists(place.filePath(QStringLiteral("x.txt"))));
    QVERIFY(window.logConsole()->lines().last().contains(QStringLiteral("simple file list")));
    // A filter that cannot be read: its export is not written, rather than one with every file
    CommandRunner second(&window, &views);
    QSignalSpy secondFinished(&second, &CommandRunner::finished);
    second.run(commands({QStringLiteral("scan"), place.path(), QStringLiteral("filter"), QStringLiteral(">5 lightyears"),
                         QStringLiteral("export"), QStringLiteral("Simple file list"), place.filePath(QStringLiteral("y.txt")),
                         QStringLiteral("autoclose")}));
    QVERIFY(secondFinished.wait(10000));
    QCOMPARE(secondFinished.first().first().toInt(), 1);
    QVERIFY(!QFile::exists(place.filePath(QStringLiteral("y.txt"))));
    // A path that does not exist, with autoclose: no box waits for a click; the log says why, and the run ends with 1
    CommandRunner third(&window, &views);
    QSignalSpy thirdFinished(&third, &CommandRunner::finished);
    const QString missing = place.filePath(QStringLiteral("no such folder"));
    QVERIFY(!third.run(commands({QStringLiteral("scan"), missing, QStringLiteral("export"), QStringLiteral("Summary"),
                                 place.filePath(QStringLiteral("z.txt")), QStringLiteral("autoclose")})));
    QVERIFY(thirdFinished.wait(10000));
    QCOMPARE(thirdFinished.first().first().toInt(), 1);
    QVERIFY(window.logConsole()->lines().join(QLatin1Char('\n')).contains(missing));
}

void TestCommandRunner::the_person_taking_over_cancels_what_waits()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.show();
    CommandRunner runner(&window, &views);
    QSignalSpy finished(&runner, &CommandRunner::finished);
    // A scan of a folder still being read: the export waits
    runner.run(commands({QStringLiteral("scan"), place.path(), QStringLiteral("export"), QStringLiteral("Summary"),
                         place.filePath(QStringLiteral("sum.txt")), QStringLiteral("autoclose")}));
    QVERIFY(runner.isWaiting());
    // An event the program makes itself is no action of the person's
    QKeyEvent press(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    static_cast<QObject&>(runner).eventFilter(&window, &press);
    QVERIFY(runner.isWaiting());
    // A key the person presses
    QSpontaneKeyEvent::setSpontaneous(&press);
    static_cast<QObject&>(runner).eventFilter(&window, &press);
    QVERIFY(!runner.isWaiting());
    QTest::qWait(500);
    QVERIFY(finished.isEmpty());  // no autoclose
    QVERIFY(!QFile::exists(place.filePath(QStringLiteral("sum.txt"))));
}

void TestCommandRunner::autoclose_without_an_export_waits_for_the_scan()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    CommandRunner runner(&window, &views);
    bool scanDoneAtClose = false;
    connect(&runner, &CommandRunner::finished, this, [&views, &scanDoneAtClose] {
        scanDoneAtClose = !views.activeView()->scanner()->isScanning() && !views.activeView()->isFiltering();
    });
    QSignalSpy finished(&runner, &CommandRunner::finished);
    QVERIFY(runner.run(commands({QStringLiteral("scan"), place.path(), QStringLiteral("filter"), QStringLiteral(">1mb"),
                                 QStringLiteral("autoclose")})));
    QVERIFY(finished.wait(10000));
    QCOMPARE(finished.first().first().toInt(), 0);
    QVERIFY(scanDoneAtClose);
}

QTEST_MAIN(TestCommandRunner)
#include "test_command_runner.moc"
