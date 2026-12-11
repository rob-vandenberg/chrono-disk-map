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
// test_views.cpp 0.0.10

// --- Version history ----------------------------------------------------
// v0.0.10: The colour styles and the toggles (chapters 10, 11)
// v0.0.9: Navigation, selection, the detail level, the tooltip (chapters 6, 7, 5.3)
// v0.0.8: Initial release: the views of SPECIFICATION.md 3.3, 5.1, 5.2 and chapter 12

class TestViews : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void a_view_shows_its_scan_and_says_when_it_is_ready();
    void a_view_below_a_scanned_place_shares_its_master_scan();
    void closing_the_last_view_frees_the_master_scan();
    void double_click_zooms_in_and_back_selects_the_folder_left();
    void upper_level_and_home_go_up_and_are_disabled_at_the_top();
    void the_detail_level_has_its_limits();
    void the_tooltip_tells_about_a_folder();
    void file_classes_colour_files_by_their_extension();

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

namespace {
NodeIndex childNamed(const FileTree& tree, NodeIndex folder, const QString& name)
{
    for (NodeIndex child : tree.children(folder)) {
        if (tree.name(child) == name)
            return child;
    }
    return noNode;
}
}

void TestViews::double_click_zooms_in_and_back_selects_the_folder_left()
{
    QTemporaryDir place;
    makePlace(place);
    AppSettings settings;
    settings.zoomAnimationDuration = 0;
    MainWindow window;
    ViewManager views(&window, settings);
    window.resize(800, 600);
    window.show();
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const FileTree& tree = *view->scanner()->tree();
    const NodeIndex photos = childNamed(tree, tree.root(), QStringLiteral("photos"));
    const MapLayout& layout = view->map()->layout();
    QPointF header;
    for (const MapBlock& block : layout.blocks) {
        if (block.node == photos)
            header = block.rect.topLeft() + QPointF(4, 4);
    }
    QTest::mouseDClick(view->map(), Qt::LeftButton, {}, header.toPoint());
    QCOMPARE(view->map()->focus(), photos);
    QCOMPARE(view->windowTitle(), place.filePath(QStringLiteral("photos")) + QStringLiteral(" - Ready"));
    QVERIFY(window.backAction->isEnabled());
    window.backAction->trigger();
    QCOMPARE(view->map()->focus(), tree.root());
    QCOMPARE(view->map()->selected(), photos);
    QVERIFY(window.forwardAction->isEnabled());
    window.forwardAction->trigger();
    QCOMPARE(view->map()->focus(), photos);
}

void TestViews::upper_level_and_home_go_up_and_are_disabled_at_the_top()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    QVERIFY(!window.upperLevelAction->isEnabled());
    QVERIFY(!window.homeAction->isEnabled());
    const FileTree& tree = *view->scanner()->tree();
    const NodeIndex photos = childNamed(tree, tree.root(), QStringLiteral("photos"));
    view->zoomInto(childNamed(tree, photos, QStringLiteral("2024")));
    QVERIFY(window.upperLevelAction->isEnabled());
    window.upperLevelAction->trigger();
    QCOMPARE(view->map()->focus(), photos);
    window.homeAction->trigger();
    QCOMPARE(view->map()->focus(), tree.root());
    QVERIFY(!window.homeAction->isEnabled());
}

void TestViews::the_detail_level_has_its_limits()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    ViewWindow* view = views.openView(place.path());
    QCOMPARE(view->detailLevel(), 3);  // "Initial detail level"
    for (int press = 0; press < 20; ++press)
        window.moreDetailAction->trigger();
    QCOMPARE(view->detailLevel(), 15);
    QVERIFY(!window.moreDetailAction->isEnabled());
    for (int press = 0; press < 20; ++press)
        window.lessDetailAction->trigger();
    QCOMPARE(view->detailLevel(), 1);
    QVERIFY(!window.lessDetailAction->isEnabled());
}

void TestViews::the_tooltip_tells_about_a_folder()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    const FileTree& tree = *view->scanner()->tree();
    const QStringList lines = view->map()->toolTipText(childNamed(tree, tree.root(), QStringLiteral("photos")))
                                  .split(QLatin1Char('\n'));
    QCOMPARE(lines[0], QStringLiteral("photos"));
    QVERIFY(lines[1].contains(QStringLiteral(" [")));
    QCOMPARE(lines[2], QStringLiteral("Containing: 3 items"));
    QCOMPARE(lines[3], QStringLiteral("(Double click to zoom)"));
    const QStringList file = view->map()->toolTipText(childNamed(tree, tree.root(), QStringLiteral("notes.txt")))
                                 .split(QLatin1Char('\n'));
    QCOMPARE(file[0], QStringLiteral("notes.txt"));
    QVERIFY(file[2].startsWith(QStringLiteral("Created: ")));
}

void TestViews::file_classes_colour_files_by_their_extension()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    const FileTree& tree = *view->scanner()->tree();
    const NodeIndex photos = childNamed(tree, tree.root(), QStringLiteral("photos"));
    const NodeIndex picture = childNamed(tree, photos, QStringLiteral("a.jpg"));
    const NodeIndex notes = childNamed(tree, tree.root(), QStringLiteral("notes.txt"));
    QCOMPARE(view->map()->baseColour(picture), m_settings.fileColour);  // Flat Colors, the default style
    QVERIFY(!window.fileClassesAction->isChecked());
    window.fileClassesAction->trigger();
    QVERIFY(window.fileClassesAction->isChecked());
    QCOMPARE(view->map()->baseColour(picture), QColor(0x00, 0xff, 0x00));  // Pictures/Images
    QCOMPARE(view->map()->baseColour(notes), m_settings.fileColour);       // no class
    QCOMPARE(view->map()->baseColour(photos), m_settings.folderColour);
    window.freeSpaceAction->trigger();
    QVERIFY(view->map()->showFreeSpace());
    QVERIFY(window.freeSpaceAction->isChecked());
}

QTEST_MAIN(TestViews)
#include "test_views.moc"
