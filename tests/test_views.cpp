#include "core/scanner.h"
#include "ui/app_settings.h"
#include "ui/main_window.h"
#include "ui/map_widget.h"
#include "ui/view_manager.h"
#include "ui/view_window.h"

#include <QDir>
#include <QFile>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_views.cpp 0.0.8

// --- Version history ----------------------------------------------------
// v0.0.8: Initial release: the views of SPECIFICATION.md 3.3, 5.1, 5.2 and chapter 12

class TestViews : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void a_view_shows_its_scan_and_says_when_it_is_ready();
    void a_view_below_a_scanned_place_shares_its_master_scan();
    void closing_the_last_view_frees_the_master_scan();

private:
    static void makePlace(const QTemporaryDir& place);
    static void waitUntilReady(ViewWindow* view);
    AppSettings m_settings;
};

void TestViews::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
}

void TestViews::makePlace(const QTemporaryDir& place)
{
    QDir(place.path()).mkpath(QStringLiteral("photos/2024"));
    for (const char* name : {"photos/a.jpg", "photos/2024/b.jpg", "notes.txt"}) {
        QFile file(place.filePath(QLatin1String(name)));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QByteArray(200000, 'x'));
    }
}

void TestViews::waitUntilReady(ViewWindow* view)
{
    QSignalSpy finished(view->scanner(), &Scanner::finished);
    if (view->scanner()->isRunning())
        QVERIFY(finished.wait(20000));
}

void TestViews::a_view_shows_its_scan_and_says_when_it_is_ready()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.resize(800, 600);
    window.show();
    ViewWindow* view = views.openView(place.path());
    QVERIFY(view);
    QVERIFY(window.viewArea()->subWindowList().first()->isMaximized());  // the first view fills the area
    waitUntilReady(view);
    QCOMPARE(view->windowTitle(), place.path() + QStringLiteral(" - Ready"));
    QCOMPARE(view->statusText(), QStringLiteral("Ready"));
    QCOMPARE(window.windowTitle(), QStringLiteral("Chrono Disk Map ") + QCoreApplication::applicationVersion()
                                       + QStringLiteral(" - [") + view->windowTitle() + QStringLiteral("]"));
    QVERIFY(window.closeViewAction->isEnabled());
    // The map has the focus, its two folders' blocks and the files
    QVERIFY(view->map()->layout().blocks.size() >= 4);
}

void TestViews::a_view_below_a_scanned_place_shares_its_master_scan()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    ViewWindow* top = views.openView(place.path());
    waitUntilReady(top);
    ViewWindow* below = views.openView(place.filePath(QStringLiteral("photos")));
    QVERIFY(below);
    QCOMPARE(below->scanner(), top->scanner());
    QCOMPARE(views.masterScanCount(), std::size_t(1));
    QCOMPARE(below->windowTitle(), place.filePath(QStringLiteral("photos")) + QStringLiteral(" - Ready"));
    QCOMPARE(window.viewArea()->subWindowList().size(), qsizetype(2));
}

void TestViews::closing_the_last_view_frees_the_master_scan()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    QCOMPARE(views.masterScanCount(), std::size_t(1));
    window.viewArea()->closeAllSubWindows();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(views.masterScanCount(), std::size_t(0));
    QVERIFY(!window.closeViewAction->isEnabled());
}

QTEST_MAIN(TestViews)
#include "test_views.moc"
