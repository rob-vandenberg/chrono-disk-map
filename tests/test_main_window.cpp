#include "ui/app_settings.h"
#include "ui/main_window.h"

#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTest>
#include <QToolBar>

// --- Version ------------------------------------------------------------
// test_main_window.cpp 1.0.45

// --- Version history ----------------------------------------------------
// v1.0.45: The detail tips with their standard keys
// v1.0.43: A changed key shows in the toolbar tip at once
// v0.0.12: The master status with the scan's progress
// v0.0.6: Initial release: the main window of SPECIFICATION.md chapter 2, the settings of chapter 14

class TestMainWindow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void the_toolbar_has_twelve_buttons_in_five_groups();
    void without_a_view_only_new_is_enabled();
    void the_title_and_status_bar_show_name_version_and_status();
    void the_settings_start_at_their_defaults_and_are_kept();
};

void TestMainWindow::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);  // the settings go to a test folder, never the user's
    QApplication::setApplicationVersion(QStringLiteral("9.9.9"));
}

void TestMainWindow::the_toolbar_has_twelve_buttons_in_five_groups()
{
    MainWindow window;
    QToolBar* bar = window.findChild<QToolBar*>(QStringLiteral("toolbar"));
    QVERIFY(bar);
    QStringList shape;
    for (QAction* action : bar->actions())
        shape << (action->isSeparator() ? QStringLiteral("|") : QStringLiteral("b"));
    QCOMPARE(shape.join(QString()), QStringLiteral("b|bbbb|bb|bb|bbb"));
    QCOMPARE(window.backAction->toolTip(), QStringLiteral("Go back (Backspace)"));
    QCOMPARE(window.unknownSpaceAction->toolTip(),
             QStringLiteral("Show unaccessible (or not yet scanned) space (Ctrl+U)"));
    QCOMPARE(window.lessDetailAction->toolTip(), QStringLiteral("Less detail (Ctrl -)"));
    QCOMPARE(window.moreDetailAction->toolTip(), QStringLiteral("More detail (Ctrl +)"));
    // A key changed in Settings > Keyboard shortcuts shows in the tip at once; none without a key
    window.backAction->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Left));
    QCOMPARE(window.backAction->toolTip(), QStringLiteral("Go back (Alt+Left)"));
    window.backAction->setShortcuts({});
    QCOMPARE(window.backAction->toolTip(), QStringLiteral("Go back"));
    window.backAction->setShortcut(QKeySequence(Qt::Key_Backspace));
    QVERIFY(window.fileClassesAction->isCheckable());
    QVERIFY(!window.backAction->icon().isNull());
}

void TestMainWindow::without_a_view_only_new_is_enabled()
{
    MainWindow window;
    QToolBar* bar = window.findChild<QToolBar*>(QStringLiteral("toolbar"));
    for (QAction* action : bar->actions()) {
        if (!action->isSeparator())
            QCOMPARE(action->isEnabled(), action == window.newViewAction);
    }
    QVERIFY(!window.exportAction->isEnabled());
}

void TestMainWindow::the_title_and_status_bar_show_name_version_and_status()
{
    MainWindow window;
    QCOMPARE(window.windowTitle(), QStringLiteral("Chrono Disk Map 9.9.9"));
    QCOMPARE(window.masterStatusText(), QStringLiteral("Master status: Ready"));
    QVERIFY(window.masterStatusProgress() < 0);
    window.setMasterStatus(QStringLiteral("Scanning..."));
    QCOMPARE(window.masterStatusText(), QStringLiteral("Master status: Scanning..."));
    // A scan of known size: the percentage, and the bar filled that far (SPECIFICATION.md 2.4)
    window.setMasterStatus(QStringLiteral("Scanning..."), 0.456);
    QCOMPARE(window.masterStatusText(), QStringLiteral("Master status: Scanning... 45%"));
    QCOMPARE(window.masterStatusProgress(), 0.456);
    window.setMasterStatus(QStringLiteral("Ready"));
    QVERIFY(window.masterStatusProgress() < 0);
}

void TestMainWindow::the_settings_start_at_their_defaults_and_are_kept()
{
    AppSettings settings = AppSettings::load();
    QCOMPARE(settings.initialDetailLevel, 3);
    QCOMPARE(settings.fontPointSize(), 8.0);
    QCOMPARE(settings.minimumPixels(), 8.0);
    QCOMPARE(settings.zoomMilliseconds(), 300);
    QCOMPARE(settings.framesPerSecond(), 30);
    QCOMPARE(settings.haloLevelCount(), 3);
    QCOMPARE(settings.fileClasses.size(), qsizetype(5));
    settings.initialDetailLevel = 7;
    settings.folderColour = QColor(1, 2, 3);
    settings.fileClasses[0].extensions = {QStringLiteral("zip")};
    settings.save();
    const AppSettings again = AppSettings::load();
    QCOMPARE(again.initialDetailLevel, 7);
    QCOMPARE(again.folderColour, QColor(1, 2, 3));
    QCOMPARE(again.fileClasses[0].extensions, QStringList({QStringLiteral("zip")}));
    settings.fileClasses.clear();
    settings.save();
    QVERIFY(AppSettings::load().fileClasses.isEmpty());  // deleted classes stay deleted
    AppSettings().save();  // leave the test folder at the defaults
}

QTEST_MAIN(TestMainWindow)
#include "test_main_window.moc"
