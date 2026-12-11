#include "core/scanner.h"
#include "ui/app_settings.h"
#include "ui/main_window.h"
#include "ui/map_widget.h"
#include "ui/view_manager.h"
#include "ui/view_window.h"

#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QPushButton>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_views.cpp 0.1.13

// --- Version history ----------------------------------------------------
// v0.1.13: The filter (chapter 8)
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
    void the_filter_shows_only_what_matches_and_keeps_the_last_valid_one();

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

void TestViews::the_filter_shows_only_what_matches_and_keeps_the_last_valid_one()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.resize(800, 600);
    window.show();
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    const FileTree& tree = *view->scanner()->tree();
    const qint64 everything = tree.node(tree.root()).diskSize;
    qint64 pictures = 0;
    for (NodeIndex node = 0; node < tree.nodeCount(); ++node)
        if (tree.name(node).endsWith(QStringLiteral(".jpg")))
            pictures += tree.node(node).diskSize;
    auto* field = view->findChild<QLineEdit*>();
    auto* button = view->findChild<QPushButton*>();
    QVERIFY(!button->isEnabled());
    // Typing enables the button; Enter applies the filter, and the button greys out again (8.1)
    QTest::keyClicks(field, QStringLiteral("*.JPG"));
    QVERIFY(button->isEnabled());
    QTest::keyClick(field, Qt::Key_Return);
    QVERIFY(!button->isEnabled());
    QTRY_VERIFY_WITH_TIMEOUT(!view->isFiltering(), 10000);
    QCOMPARE(window.masterStatusText(), QStringLiteral("Master status: Ready"));
    // Only the pictures count: the folders show the totals of what matches (8.2)
    QCOMPARE(view->map()->shownSize(tree.root()), pictures);
    for (const MapBlock& block : view->map()->layout().blocks)
        if (block.node != noNode && !tree.node(block.node).isFolder())
            QVERIFY(tree.name(block.node).endsWith(QStringLiteral(".jpg")));
    // The tooltip of the top folder tells about the two pictures only
    QVERIFY(view->map()->toolTipText(tree.root()).contains(QStringLiteral("Containing: 2 items")));
    // A filter that cannot be read turns red and leaves the last valid one applied (8.6.9)
    field->setText(QStringLiteral(">5 lightyears"));
    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(field->palette().color(QPalette::Text), QColor(Qt::red));
    QCOMPARE(view->appliedFilter(), QStringLiteral("*.JPG"));
    QCOMPARE(view->map()->shownSize(tree.root()), pictures);
    // Nothing matches: one block, the focus with 0b (8.4)
    field->setText(QStringLiteral("*.nothing"));
    QTest::keyClick(field, Qt::Key_Return);
    QVERIFY(field->palette().color(QPalette::Text) != QColor(Qt::red));
    QTRY_VERIFY_WITH_TIMEOUT(!view->isFiltering(), 10000);
    QCOMPARE(view->map()->layout().blocks.size(), std::size_t(1));
    QCOMPARE(view->map()->layout().blocks.front().kind, MapBlock::Kind::closedFolder);
    // An empty filter shows everything again
    field->clear();
    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(view->map()->shownSize(tree.root()), everything);
    QCOMPARE(view->statusText(), QStringLiteral("Ready"));
    // A view closed while it filters leaves no "Filtering..." behind
    field->setText(QStringLiteral("*.txt"));
    QTest::keyClick(field, Qt::Key_Return);
    QVERIFY(view->isFiltering());
    QCOMPARE(window.masterStatusText(), QStringLiteral("Master status: Filtering..."));
    window.viewArea()->closeAllSubWindows();
    QTRY_COMPARE_WITH_TIMEOUT(window.viewArea()->subWindowList().size(), qsizetype(0), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(window.masterStatusText(), QStringLiteral("Master status: Ready"), 5000);
}

QTEST_MAIN(TestViews)
#include "test_views.moc"
