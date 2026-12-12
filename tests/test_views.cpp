#include "core/launcher.h"
#include "core/root_mode.h"
#include "core/scanner.h"
#include "core/us_english.h"
#include "ui/settings/theme.h"
#include "ui/app_settings.h"
#include "ui/file_clipboard.h"
#include "ui/file_manager.h"
#include "ui/log_console.h"
#include "ui/start_dialog.h"
#include "core/mount_table.h"
#include "core/snapshot.h"
#include "ui/main_window.h"
#include "ui/map_widget.h"
#include "ui/properties_dialog.h"
#include "ui/view_manager.h"
#include "ui/view_window.h"
#include "ui/settings_dialog.h"
#include "ui/export_window.h"

#include <QDir>
#include <QApplication>
#include <QFile>
#include <QFileInfo>
#include <QLineEdit>
#include <QInputDialog>
#include <QMenu>
#include <QMimeData>
#include <QMessageBox>
#include <QTimer>
#include <QPushButton>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTabWidget>
#include <QToolBar>
#include <QWidgetAction>
#include <QTest>
#include <QToolButton>

// --- Version ------------------------------------------------------------
// test_views.cpp 1.0.29

// --- Version history ----------------------------------------------------
// v1.0.29: US English installed, as in the program, for the plural forms
// v1.0.28: A filter that cannot be read turns the theme's danger colour
// v0.3.26: Open containing folder asks the file manager to show the element itself
// v0.3.25: Every icon is our own and shows without a desktop theme
// v0.3.24: More detail stops at the deepest level; the level shows in the status bar
// v0.3.23: The log's sign in the status bar; the console never opens by itself
// v0.2.21: Every key of chapter 17
// v0.2.19: A snapshot opens as a view
// v0.2.17: The log console, changes on the disk in a view
// v0.1.16: The full right-click menu, Rename, Copy and Cut, Properties (6.5)
// v0.1.15: The Windows menu's list, the two tilings, a new master scan, the scan of a view (chapter 12, 4.9)
// v0.1.14: The colour tags and their keys, Move to Trash (chapter 9, 6.5)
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
    void tags_follow_their_keys_and_a_tag_filter_follows_the_tags();
    void move_to_trash_asks_first_and_takes_the_element_out();
    void the_windows_menu_lists_the_views_and_the_tilings_differ();
    void a_new_master_scan_reads_everything_again_and_keeps_the_place();
    void scanning_a_view_again_brings_in_what_changed();
    void the_menu_offers_what_fits_the_element();
    void rename_changes_the_name_on_the_disk_and_in_the_map_or_refuses();
    void copy_and_cut_put_the_element_on_the_clipboard_for_file_managers();
    void properties_show_the_element();
    void the_log_console_never_opens_by_itself_and_the_sign_counts_its_lines();
    void as_root_nothing_on_the_disk_is_changed();
    void more_detail_stops_at_the_deepest_level_and_the_level_shows();
    void every_icon_is_our_own_and_shows_without_a_desktop_theme();
    void open_containing_folder_asks_the_file_manager_to_select_the_element();
    void a_change_on_the_disk_shows_in_the_view_and_the_log();
    void a_filter_follows_changes_without_starting_over();
    void a_snapshot_opens_as_a_view_of_its_own();
    void a_file_that_is_no_snapshot_keeps_the_start_dialog_open();
    void every_key_of_chapter_17_does_its_work();

private:
    static void makePlace(const QTemporaryDir& place);
    static void waitUntilReady(ViewWindow* view);
    static void answerNextQuestion(QMessageBox::StandardButton button);
    static NodeIndex nodeNamed(const FileTree& tree, const QString& name);
    AppSettings m_settings;
};

void TestViews::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    installUsEnglish();  // the plural forms, as the program has them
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
    QDir(place.path()).mkpath(QStringLiteral("1/2/3/4/5/6/7/8/9/10/11/12/13/14/15/16/17/18/19/20"));  // deeper than 15
    MainWindow window;
    ViewManager views(&window, m_settings);
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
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
    QCOMPARE(field->palette().color(QPalette::Text), chrono_disk_map::themeColour(chrono_disk_map::ThemeColour::Danger));
    QCOMPARE(view->appliedFilter(), QStringLiteral("*.JPG"));
    QCOMPARE(view->map()->shownSize(tree.root()), pictures);
    // Nothing matches: one block, the focus with 0b (8.4)
    field->setText(QStringLiteral("*.nothing"));
    QTest::keyClick(field, Qt::Key_Return);
    QVERIFY(field->palette().color(QPalette::Text) != chrono_disk_map::themeColour(chrono_disk_map::ThemeColour::Danger));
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

void TestViews::answerNextQuestion(QMessageBox::StandardButton button)
{
    QTimer::singleShot(0, [button] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        QVERIFY(box);
        box->button(button)->click();
    });
}

NodeIndex TestViews::nodeNamed(const FileTree& tree, const QString& name)
{
    for (NodeIndex node = 0; node < tree.nodeCount(); ++node)
        if (tree.name(node) == name && !(tree.node(node).flags & NodeFlag::removed))
            return node;
    return noNode;
}

void TestViews::tags_follow_their_keys_and_a_tag_filter_follows_the_tags()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.resize(800, 600);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    const FileTree& tree = *view->scanner()->tree();
    const NodeIndex notes = nodeNamed(tree, QStringLiteral("notes.txt"));
    view->map()->setSelected(notes);
    // Ctrl+1 tags red, again untags (9.1)
    window.tagActions[0]->trigger();
    QCOMPARE(tree.node(notes).tag(), 1);
    window.tagActions[0]->trigger();
    QCOMPARE(tree.node(notes).tag(), 0);
    window.tagActions[3]->trigger();
    QCOMPARE(tree.node(notes).tag(), 4);
    // A filter on a tag shows the tagged element; a folder's tag counts for what is inside it (9.4)
    auto* field = view->findChild<QLineEdit*>();
    field->setText(QStringLiteral(":blue"));
    QTest::keyClick(field, Qt::Key_Return);
    QTRY_VERIFY_WITH_TIMEOUT(!view->isFiltering(), 10000);
    QCOMPARE(view->map()->shownSize(tree.root()), tree.node(notes).diskSize);
    const NodeIndex photos = nodeNamed(tree, QStringLiteral("photos"));
    view->map()->setSelected(photos);
    window.tagActions[3]->trigger();
    QTRY_VERIFY_WITH_TIMEOUT(!view->isFiltering(), 10000);
    const qint64 pictures = tree.node(nodeNamed(tree, QStringLiteral("a.jpg"))).diskSize
                            + tree.node(nodeNamed(tree, QStringLiteral("b.jpg"))).diskSize;
    QCOMPARE(view->map()->shownSize(photos), pictures);
    QCOMPARE(view->map()->shownSize(tree.root()), tree.node(notes).diskSize + pictures);
    // 2 outside the filter field tags yellow, like Ctrl+2
    view->map()->setFocus();
    view->map()->setSelected(notes);
    QTest::keyClick(view->map(), Qt::Key_2);
    QCOMPARE(tree.node(notes).tag(), 2);
    // 1 typed in the filter field is text, not a tag
    field->setFocus();
    field->clear();
    QTest::keyClick(field, Qt::Key_1);
    QCOMPARE(field->text(), QStringLiteral("1"));
    QCOMPARE(tree.node(photos).tag(), 4);
    // Ctrl+0 while the filter runs again after a tag change: a message, and the tags stay (9.6)
    window.tagActions[2]->trigger();
    QVERIFY(view->isFiltering());
    answerNextQuestion(QMessageBox::Ok);
    window.removeTagsAction->trigger();
    QCOMPARE(tree.node(photos).tag(), 4);
    // Once the filter is done, Ctrl+0 takes every tag in the view away
    QTRY_VERIFY_WITH_TIMEOUT(!view->isFiltering(), 10000);
    window.removeTagsAction->trigger();
    QCOMPARE(tree.node(notes).tag(), 0);
    QCOMPARE(tree.node(photos).tag(), 0);
}

void TestViews::move_to_trash_asks_first_and_takes_the_element_out()
{
    // In the test mode of Qt the Trash is a folder of its own, never the person's real Trash
    const QString testData = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    QVERIFY(QDir().mkpath(testData));
    QTemporaryDir place(testData + QStringLiteral("/trash-test-XXXXXX"));
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.resize(800, 600);
    window.show();
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    const FileTree& tree = *view->scanner()->tree();
    const NodeIndex photos = nodeNamed(tree, QStringLiteral("photos"));
    const qint64 total = tree.node(tree.root()).diskSize;
    const qint64 photosSize = tree.node(photos).diskSize;
    view->zoomInto(nodeNamed(tree, QStringLiteral("2024")));
    // Cancel changes nothing
    answerNextQuestion(QMessageBox::Cancel);
    view->moveToTrash(photos);
    QVERIFY(QFileInfo::exists(place.filePath(QStringLiteral("photos"))));
    QCOMPARE(tree.node(tree.root()).diskSize, total);
    // Yes moves it to the Trash: it leaves the map, the totals shrink, a focus inside it moves up
    answerNextQuestion(QMessageBox::Yes);
    view->moveToTrash(photos);
    QVERIFY(!QFileInfo::exists(place.filePath(QStringLiteral("photos"))));
    QCOMPARE(tree.node(tree.root()).diskSize, total - photosSize);
    QCOMPARE(view->map()->focus(), tree.root());
    for (const MapBlock& block : view->map()->layout().blocks)
        QVERIFY(block.node == noNode || !(tree.node(block.node).flags & NodeFlag::removed));
    // What the test put in the test Trash goes
    const QString trash = testData + QStringLiteral("/Trash");
    QDir(trash + QStringLiteral("/files/photos")).removeRecursively();
    QFile::remove(trash + QStringLiteral("/info/photos.trashinfo"));
}

void TestViews::the_windows_menu_lists_the_views_and_the_tilings_differ()
{
    QTemporaryDir first;
    QTemporaryDir second;
    makePlace(first);
    makePlace(second);
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.resize(800, 600);
    window.show();
    ViewWindow* one = views.openView(first.path());
    ViewWindow* two = views.openView(second.path());
    waitUntilReady(one);
    waitUntilReady(two);
    // One item per view, by its path, the active one checked; choosing one activates it (3.3)
    emit window.windowsMenu()->aboutToShow();
    QStringList listed;
    QAction* firstItem = nullptr;
    for (QAction* action : window.windowsMenu()->actions()) {
        if (action->text() == first.path() || action->text() == second.path()) {
            listed << action->text();
            if (action->text() == first.path())
                firstItem = action;
            QCOMPARE(action->isChecked(), action->text() == second.path());
        }
    }
    QCOMPARE(listed, (QStringList{first.path(), second.path()}));
    firstItem->trigger();
    QCOMPARE(window.viewArea()->activeSubWindow()->widget(), one);
    // Listing again does not add the views twice
    emit window.windowsMenu()->aboutToShow();
    int items = 0;
    for (QAction* action : window.windowsMenu()->actions())
        items += action->text() == first.path() ? 1 : 0;
    QCOMPARE(items, 1);
    // Tile Horizontally: one above the other, full width; Tile Vertically: side by side, full height
    const QRect area = window.viewArea()->viewport()->rect();
    window.tileHorizontallyAction->trigger();
    for (QMdiSubWindow* frame : window.viewArea()->subWindowList())
        QCOMPARE(frame->width(), area.width());
    window.tileVerticallyAction->trigger();
    for (QMdiSubWindow* frame : window.viewArea()->subWindowList())
        QCOMPARE(frame->height(), area.height());
}

void TestViews::a_new_master_scan_reads_everything_again_and_keeps_the_place()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.resize(800, 600);
    window.show();
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    view->zoomInto(view->scanner()->findFolder(QFile::encodeName(place.filePath(QStringLiteral("photos/2024")))));
    QFile added(place.filePath(QStringLiteral("photos/2024/new.jpg")));
    QVERIFY(added.open(QIODevice::WriteOnly));
    added.write(QByteArray(300000, 'y'));
    added.close();
    QVERIFY(window.masterScanAction->isEnabled());
    window.masterScanAction->trigger();
    waitUntilReady(view);
    // The view is back in its folder, the new file is in the new tree, the old history is gone
    const FileTree& tree = *view->scanner()->tree();
    QTRY_COMPARE_WITH_TIMEOUT(tree.path(view->map()->focus()), place.filePath(QStringLiteral("photos/2024")), 5000);
    QVERIFY(nodeNamed(tree, QStringLiteral("new.jpg")) != noNode);
    QVERIFY(view->canGoBack());  // only the step from the top back into the folder
    view->goBack();
    QVERIFY(!view->canGoBack());
}

void TestViews::scanning_a_view_again_brings_in_what_changed()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.resize(800, 600);
    window.show();
    ViewWindow* top = views.openView(place.path());
    waitUntilReady(top);
    // A second view inside the folder that is scanned again shares the master scan
    ViewWindow* inner = views.openView(place.filePath(QStringLiteral("photos/2024")));
    QCOMPARE(inner->scanner(), top->scanner());
    const FileTree& tree = *top->scanner()->tree();
    const qint64 before = tree.node(tree.root()).diskSize;
    QFile added(place.filePath(QStringLiteral("photos/2024/new.jpg")));
    QVERIFY(added.open(QIODevice::WriteOnly));
    added.write(QByteArray(300000, 'y'));
    added.close();
    window.viewArea()->setActiveSubWindow(window.viewArea()->subWindowList().first());
    top->zoomInto(top->scanner()->findFolder(QFile::encodeName(place.filePath(QStringLiteral("photos")))));
    QVERIFY(window.scanViewAction->isEnabled());
    window.scanViewAction->trigger();
    QVERIFY(top->scanner()->isRunning());
    waitUntilReady(top);
    QTRY_COMPARE_WITH_TIMEOUT(tree.path(inner->map()->focus()), place.filePath(QStringLiteral("photos/2024")), 5000);
    // The new file is in, counted once, and the totals grew by it
    QVERIFY(nodeNamed(tree, QStringLiteral("new.jpg")) != noNode);
    QVERIFY(tree.node(tree.root()).diskSize > before);
    QCOMPARE(tree.path(top->map()->focus()), place.filePath(QStringLiteral("photos")));
    QCOMPARE(window.masterStatusText(), QStringLiteral("Master status: Ready"));
    // A place the person chose while the view waited for its old one stays
    window.viewArea()->setActiveSubWindow(window.viewArea()->subWindowList().last());
    window.scanViewAction->trigger();  // inner's own folder, photos/2024, is read again
    inner->goUp();
    const NodeIndex chosen = inner->map()->focus();
    waitUntilReady(inner);
    QTest::qWait(300);
    QCOMPARE(inner->map()->focus(), chosen);
}

static QStringList menuTexts(const QMenu& menu)
{
    QStringList texts;
    for (QAction* action : menu.actions())
        if (!action->isSeparator())
            texts << action->text();
    return texts;
}

void TestViews::the_menu_offers_what_fits_the_element()
{
    QTemporaryDir place;
    makePlace(place);
    QFile archive(place.filePath(QStringLiteral("box.zip")));
    QVERIFY(archive.open(QIODevice::WriteOnly));
    archive.write(QByteArray("PK\x03\x04", 4) + QByteArray(100, '\0'));
    archive.close();
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.show();
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    const FileTree& tree = *view->scanner()->tree();
    QMenu fileMenu;
    view->fillMenu(fileMenu, nodeNamed(tree, QStringLiteral("notes.txt")));
    const QStringList file = menuTexts(fileMenu);
    for (const char* item : {"Open", "Open with", "Open containing folder", "Copy", "Cut", "Copy path", "Rename...",
                             "Move to Trash", "Red", "Remove tag", "Properties"})
        QVERIFY2(file.contains(QLatin1String(item)), item);
    QVERIFY(!file.contains(QStringLiteral("Zoom in")));       // a file
    QVERIFY(!file.contains(QStringLiteral("Extract Here")));  // not an archive
    QCOMPARE(file.contains(QStringLiteral("Open Terminal Here")), !terminalCommand().isEmpty());
    QMenu folderMenu;
    view->fillMenu(folderMenu, nodeNamed(tree, QStringLiteral("photos")));
    QVERIFY(menuTexts(folderMenu).contains(QStringLiteral("Zoom in")));
    QVERIFY(!menuTexts(folderMenu).contains(QStringLiteral("Send to device")));  // a folder is not sent
    QMenu archiveMenu;
    view->fillMenu(archiveMenu, nodeNamed(tree, QStringLiteral("box.zip")));
    QCOMPARE(menuTexts(archiveMenu).contains(QStringLiteral("Extract Here")), archiveTool() != ArchiveTool::none);
    // The top folder of the scan keeps its name and place
    QMenu topMenu;
    view->fillMenu(topMenu, tree.root());
    for (QAction* action : topMenu.actions())
        if (action->text() == QStringLiteral("Rename...") || action->text() == QStringLiteral("Move to Trash"))
            QVERIFY(!action->isEnabled());
}

void TestViews::rename_changes_the_name_on_the_disk_and_in_the_map_or_refuses()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.show();
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    Scanner* scanner = view->scanner();
    const FileTree& tree = *scanner->tree();
    const NodeIndex notes = nodeNamed(tree, QStringLiteral("notes.txt"));
    QString error;
    // Refused: a name that exists, one with "/", an empty one; nothing changes
    QVERIFY(!scanner->renameElement(notes, QStringLiteral("photos"), &error));
    QVERIFY(error.contains(QStringLiteral("already exists")));
    QVERIFY(!scanner->renameElement(notes, QStringLiteral("a/b"), &error));
    QVERIFY(!scanner->renameElement(notes, QStringLiteral("  "), &error));
    QVERIFY(!scanner->renameElement(tree.root(), QStringLiteral("other"), &error));
    QVERIFY(QFileInfo::exists(place.filePath(QStringLiteral("notes.txt"))));
    QCOMPARE(tree.name(notes), QStringLiteral("notes.txt"));
    // Renamed on the disk and in the map, in its place
    QVERIFY(scanner->renameElement(notes, QStringLiteral("letters.txt"), &error));
    QVERIFY(QFileInfo::exists(place.filePath(QStringLiteral("letters.txt"))));
    QVERIFY(!QFileInfo::exists(place.filePath(QStringLiteral("notes.txt"))));
    QCOMPARE(tree.name(notes), QStringLiteral("letters.txt"));
    QCOMPARE(tree.path(notes), place.filePath(QStringLiteral("letters.txt")));
    // Through the window: the name typed in the question is used
    QTimer::singleShot(0, [] {
        auto* dialog = qobject_cast<QInputDialog*>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        dialog->setTextValue(QStringLiteral("final.txt"));
        dialog->accept();
    });
    view->renameElement(notes);
    QCOMPARE(tree.name(notes), QStringLiteral("final.txt"));
    QVERIFY(QFileInfo::exists(place.filePath(QStringLiteral("final.txt"))));
    // Spaces at the ends of a name are kept, as Linux allows them
    QVERIFY(scanner->renameElement(notes, QStringLiteral(" spaced "), &error));
    QVERIFY(QFileInfo::exists(place.filePath(QStringLiteral(" spaced "))));
    QCOMPARE(tree.name(notes), QStringLiteral(" spaced "));
}

void TestViews::copy_and_cut_put_the_element_on_the_clipboard_for_file_managers()
{
    const QString path = QStringLiteral("/home/someone/a b.txt");
    std::unique_ptr<QMimeData> copied(fileMimeData(path, false));
    QCOMPARE(copied->urls(), QList<QUrl>{QUrl::fromLocalFile(path)});
    QCOMPARE(copied->data(QStringLiteral("application/x-kde-cutselection")), QByteArray("0"));
    QCOMPARE(copied->data(QStringLiteral("x-special/gnome-copied-files")),
             QByteArray("copy\nfile:///home/someone/a%20b.txt"));
    std::unique_ptr<QMimeData> cut(fileMimeData(path, true));
    QCOMPARE(cut->data(QStringLiteral("application/x-kde-cutselection")), QByteArray("1"));
    QVERIFY(cut->data(QStringLiteral("x-special/gnome-copied-files")).startsWith("cut\n"));
}

void TestViews::properties_show_the_element()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.show();
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    const FileTree& tree = *view->scanner()->tree();
    const NodeIndex photos = nodeNamed(tree, QStringLiteral("photos"));
    PropertiesDialog properties(tree, photos, view);
    QCOMPARE(properties.valueOf(QStringLiteral("Name:")), QStringLiteral("photos"));
    QCOMPARE(properties.valueOf(QStringLiteral("Place:")), place.path());
    QVERIFY(properties.valueOf(QStringLiteral("Contains:")).startsWith(QStringLiteral("3 items")));
    QVERIFY(properties.valueOf(QStringLiteral("Size:")).contains(QLocale().toString(tree.node(photos).size)));
    QCOMPARE(properties.valueOf(QStringLiteral("Permissions:")).size(), 9);
}

void TestViews::the_log_console_never_opens_by_itself_and_the_sign_counts_its_lines()
{
    MainWindow window;
    window.show();
    LogConsole* console = window.logConsole();
    QVERIFY(!console->isVisible());
    QCOMPARE(console->windowTitle(), QStringLiteral("Chrono Disk Map Log Console"));
    auto* sign = window.findChild<QToolButton*>(QStringLiteral("logSign"));
    QVERIFY(sign);
    QVERIFY(!sign->isVisible());
    console->addLine(QStringLiteral("first"));
    console->addLine(QStringLiteral("second"));
    QVERIFY(!console->isVisible());  // never in the person's face (15.1)
    QCOMPARE(console->lines().size(), 2);
    QVERIFY(console->lines().last().endsWith(QStringLiteral("  second")));  // newest last, after its time
    QVERIFY(sign->isVisible());
    QCOMPARE(sign->text(), QStringLiteral("2"));
    QVERIFY(sign->toolTip().startsWith(QStringLiteral("2 messages")));
    sign->click();
    QVERIFY(console->isVisible());
    console->trashAction->trigger();
    QVERIFY(console->lines().isEmpty());
    QVERIFY(!sign->isVisible());
    console->dismissAction->trigger();
    QVERIFY(!console->isVisible());
    window.showLogConsoleAction->trigger();
    QVERIFY(console->isVisible());
}

void TestViews::a_change_on_the_disk_shows_in_the_view_and_the_log()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.show();
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    Scanner* scanner = view->scanner();
    QTRY_VERIFY_WITH_TIMEOUT(scanner->isWatched(scanner->tree()->root()), 5000);
    const FileTree& tree = *scanner->tree();
    QVERIFY(QFile::remove(place.filePath(QStringLiteral("notes.txt"))));
    QTRY_COMPARE_WITH_TIMEOUT(nodeNamed(tree, QStringLiteral("notes.txt")), noNode, 5000);
    // The vanished file is logged, the console stays closed and the sign shows; the view stays "Ready"
    QTRY_VERIFY_WITH_TIMEOUT(window.logConsole()->lineCount() > 0, 5000);
    QVERIFY(!window.logConsole()->isVisible());
    QVERIFY(window.logConsole()->lines().last().contains(QStringLiteral("notes.txt")));
    QCOMPARE(view->statusText(), QStringLiteral("Ready"));
}

void TestViews::a_filter_follows_changes_without_starting_over()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.show();
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    Scanner* scanner = view->scanner();
    QTRY_VERIFY_WITH_TIMEOUT(scanner->isWatched(scanner->tree()->root()), 5000);
    auto* field = view->findChild<QLineEdit*>();
    field->setText(QStringLiteral("*.jpg"));
    view->applyFilter();
    QTRY_VERIFY_WITH_TIMEOUT(!view->isFiltering(), 5000);
    const FileTree& tree = *scanner->tree();
    const FilterRun& run = view->filterRun();
    const NodeIndex photos = nodeNamed(tree, QStringLiteral("photos"));
    QCOMPARE(run.shownItemCount(photos), 2);
    // A matching file grows, a new one comes, a file that does not match grows: only what matches counts
    QFile grown(place.filePath(QStringLiteral("photos/a.jpg")));
    QVERIFY(grown.open(QIODevice::Append));
    grown.write(QByteArray(400000, 'x'));
    grown.close();
    QFile added(place.filePath(QStringLiteral("photos/c.jpg")));
    QVERIFY(added.open(QIODevice::WriteOnly));
    added.write(QByteArray(100000, 'x'));
    added.close();
    QFile other(place.filePath(QStringLiteral("notes.txt")));
    QVERIFY(other.open(QIODevice::Append));
    other.write(QByteArray(800000, 'x'));
    other.close();
    QTRY_COMPARE_WITH_TIMEOUT(run.shownItemCount(photos), 3, 5000);
    const NodeIndex a = nodeNamed(tree, QStringLiteral("a.jpg"));
    const NodeIndex c = nodeNamed(tree, QStringLiteral("c.jpg"));
    QTRY_COMPARE_WITH_TIMEOUT(run.shownSize(a), tree.node(a).diskSize, 5000);
    // The top shows the matching files only: the grown notes.txt adds nothing
    const NodeIndex b = nodeNamed(tree, QStringLiteral("b.jpg"));
    QTRY_COMPARE_WITH_TIMEOUT(run.shownSize(tree.root()),
                              tree.node(a).diskSize + tree.node(b).diskSize + tree.node(c).diskSize, 5000);
    // A matching file vanishes: it leaves the counts, and the filter never started over
    QVERIFY(QFile::remove(place.filePath(QStringLiteral("photos/2024/b.jpg"))));
    QTRY_COMPARE_WITH_TIMEOUT(run.shownItemCount(photos), 2, 5000);
    QVERIFY(!view->isFiltering());
}

void TestViews::a_snapshot_opens_as_a_view_of_its_own()
{
    QTemporaryDir place;
    makePlace(place);
    MainWindow window;
    ViewManager views(&window, m_settings);
    window.show();
    ViewWindow* scanned = views.openView(place.path());
    waitUntilReady(scanned);
    const FileTree& tree = *scanned->scanner()->tree();
    scanned->scanner()->setTag(nodeNamed(tree, QStringLiteral("notes.txt")), 3);
    QTemporaryDir store;
    const QString file = store.filePath(QStringLiteral("place.cdmsnap"));
    QVERIFY(writeSnapshot(file, tree, tree.root(), nullptr));
    ViewWindow* snapshot = views.openSnapshot(file);
    QVERIFY(snapshot);
    QVERIFY(snapshot->scanner() != scanned->scanner());  // its own master scan, never the disk's
    QCOMPARE(snapshot->windowTitle(), place.path() + QStringLiteral(" - Snapshot"));
    const FileTree& read = *snapshot->scanner()->tree();
    QCOMPARE(read.node(read.root()).diskSize, tree.node(tree.root()).diskSize);
    QCOMPARE(read.node(nodeNamed(read, QStringLiteral("notes.txt"))).tag(), 3);
    // Not scanned again, not watched
    QVERIFY(!window.masterScanAction->isEnabled());
    QVERIFY(!window.scanViewAction->isEnabled());
    QVERIFY(!snapshot->scanner()->isWatched(read.root()));
    QVERIFY(!window.freeSpaceAction->isEnabled());
    // A picture of the past never renames or trashes today's files
    QMenu menu;
    snapshot->fillMenu(menu, nodeNamed(read, QStringLiteral("notes.txt")));
    for (QAction* action : menu.actions())
        if (action->text() == QStringLiteral("Rename...") || action->text() == QStringLiteral("Move to Trash"))
            QVERIFY(!action->isEnabled());
    // A new view of the place scans the disk, never the snapshot
    QCOMPARE(views.openView(place.filePath(QStringLiteral("photos")))->scanner(), scanned->scanner());
}

void TestViews::a_file_that_is_no_snapshot_keeps_the_start_dialog_open()
{
    QTemporaryDir store;
    QFile notes(store.filePath(QStringLiteral("notes.cdmsnap")));
    QVERIFY(notes.open(QIODevice::WriteOnly));
    notes.write("not a snapshot");
    notes.close();
    StartDialog dialog(MountTable{});
    dialog.show();
    QSignalSpy requested(&dialog, &StartDialog::snapshotRequested);
    dialog.snapshotField()->setText(notes.fileName());
    answerNextQuestion(QMessageBox::Ok);
    dialog.startSnapshot();
    QVERIFY(requested.isEmpty());
    QVERIFY(dialog.isVisible());
    // A snapshot cut short passes the first look, is refused when opened, and the dialog stays open
    MainWindow window;
    ViewManager views(&window, m_settings);
    QObject::connect(&dialog, &StartDialog::snapshotRequested, &window, &MainWindow::snapshotRequested);
    QTemporaryDir place;
    makePlace(place);
    ViewWindow* scanned = views.openView(place.path());
    waitUntilReady(scanned);
    const FileTree& tree = *scanned->scanner()->tree();
    const QString whole = store.filePath(QStringLiteral("whole.cdmsnap"));
    QVERIFY(writeSnapshot(whole, tree, tree.root(), nullptr));
    QFile in(whole);
    QVERIFY(in.open(QIODevice::ReadOnly));
    QFile cut(store.filePath(QStringLiteral("cut.cdmsnap")));
    QVERIFY(cut.open(QIODevice::WriteOnly));
    cut.write(in.readAll().chopped(10));
    cut.close();
    dialog.snapshotField()->setText(cut.fileName());
    answerNextQuestion(QMessageBox::Ok);
    dialog.startSnapshot();
    QCOMPARE(requested.count(), 1);
    QVERIFY(dialog.isVisible());
    // A good one opens and closes the dialog
    dialog.snapshotField()->setText(whole);
    dialog.startSnapshot();
    QVERIFY(!dialog.isVisible());
}

void TestViews::every_key_of_chapter_17_does_its_work()
{
    QTemporaryDir place;
    makePlace(place);
    AppSettings settings;
    settings.zoomAnimationDuration = 0;
    MainWindow window;
    ViewManager views(&window, settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    const FileTree& tree = *view->scanner()->tree();
    MapWidget* map = view->map();
    map->setFocus();
    auto press = [map](int key, Qt::KeyboardModifiers modifiers = Qt::NoModifier) {
        QTest::keyClick(map, static_cast<Qt::Key>(key), modifiers);
    };
    // Detail: Ctrl+- and Ctrl++, also Ctrl+= and the keypad
    // (the sample folder is three levels deep, and a view starts at 3: down to 1 first, so every key has room)
    press(Qt::Key_Minus, Qt::ControlModifier);
    press(Qt::Key_Minus, Qt::ControlModifier);
    QCOMPARE(map->detailLevel(), 1);
    press(Qt::Key_Plus, Qt::ControlModifier);
    QCOMPARE(map->detailLevel(), 2);
    press(Qt::Key_Minus, Qt::ControlModifier);
    QCOMPARE(map->detailLevel(), 1);
    press(Qt::Key_Equal, Qt::ControlModifier);
    QCOMPARE(map->detailLevel(), 2);
    press(Qt::Key_Minus, Qt::ControlModifier | Qt::KeypadModifier);
    QCOMPARE(map->detailLevel(), 1);
    press(Qt::Key_Plus, Qt::ControlModifier | Qt::KeypadModifier);
    QCOMPARE(map->detailLevel(), 2);
    // Styles and spaces
    const bool classes = map->fileClassesStyle();
    press(Qt::Key_T, Qt::ControlModifier);
    QCOMPARE(map->fileClassesStyle(), !classes);
    const bool free = map->showFreeSpace();
    press(Qt::Key_F, Qt::ControlModifier);
    QCOMPARE(map->showFreeSpace(), !free);
    const bool unknown = map->showUnknownSpace();
    press(Qt::Key_U, Qt::ControlModifier);
    QCOMPARE(map->showUnknownSpace(), !unknown);
    // Navigation: into a folder, Upper level, Backspace, Shift+Backspace, Ctrl+Home
    const NodeIndex photos = nodeNamed(tree, QStringLiteral("photos"));
    const NodeIndex year = nodeNamed(tree, QStringLiteral("2024"));
    view->zoomInto(photos);
    view->zoomInto(year);
    QCOMPARE(map->focus(), year);
    press(Qt::Key_Up, Qt::ControlModifier);
    QCOMPARE(map->focus(), photos);
    press(Qt::Key_Backspace);
    QCOMPARE(map->focus(), year);
    press(Qt::Key_Backspace, Qt::ShiftModifier);
    QCOMPARE(map->focus(), photos);
    press(Qt::Key_Home, Qt::ControlModifier);
    QCOMPARE(map->focus(), tree.root());
    // Tags: Ctrl+1 and 3 without Ctrl; Ctrl+0 and 0 remove every tag in the view
    map->setSelected(photos);
    press(Qt::Key_1, Qt::ControlModifier);
    QCOMPARE(tree.node(photos).tag(), 1);
    press(Qt::Key_3);
    QCOMPARE(tree.node(photos).tag(), 3);
    press(Qt::Key_0);
    QCOMPARE(tree.node(photos).tag(), 0);
    // Backspace in the filter field edits the text, and Enter applies the filter
    auto* field = view->findChild<QLineEdit*>();
    field->setFocus();
    QTest::keyClicks(field, QStringLiteral("*.txtx"));
    QTest::keyClick(field, Qt::Key_Backspace);
    QCOMPARE(field->text(), QStringLiteral("*.txt"));
    QCOMPARE(map->focus(), tree.root());
    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(view->appliedFilter(), QStringLiteral("*.txt"));
    // Ctrl+N: the start dialog
    press(Qt::Key_N, Qt::ControlModifier);
    QTRY_VERIFY_WITH_TIMEOUT(window.findChild<StartDialog*>() && window.findChild<StartDialog*>()->isVisible(), 2000);
}

void TestViews::as_root_nothing_on_the_disk_is_changed()
{
    QTemporaryDir place;
    makePlace(place);
    AppSettings settings;
    MainWindow window;
    ViewManager views(&window, settings);
    window.show();
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    const FileTree& tree = *view->scanner()->tree();
    const NodeIndex notes = nodeNamed(tree, QStringLiteral("notes.txt"));
    rootModeForTests() = true;
    window.updateTitle();
    QVERIFY(window.windowTitle().startsWith(QStringLiteral("Chrono Disk Map (root) ")));
    QMenu menu;
    view->fillMenu(menu, notes);
    int switchedOff = 0;
    for (QAction* action : menu.actions())
        if (action->text() == QStringLiteral("Rename...") || action->text() == QStringLiteral("Move to Trash")) {
            QVERIFY(!action->isEnabled());
            ++switchedOff;
        }
    QCOMPARE(switchedOff, 2);
    view->moveToTrash(notes);  // even when asked directly, the file stays
    QVERIFY(QFile::exists(place.filePath(QStringLiteral("notes.txt"))));
    rootModeForTests() = false;
    window.updateTitle();
    QVERIFY(!window.windowTitle().contains(QStringLiteral("(root)")));
}

void TestViews::more_detail_stops_at_the_deepest_level_and_the_level_shows()
{
    QTemporaryDir place;
    makePlace(place);  // three levels: photos, 2024, b.jpg
    AppSettings settings;
    settings.zoomAnimationDuration = 0;
    settings.initialDetailLevel = 3;
    MainWindow window;
    ViewManager views(&window, settings);
    window.show();
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    auto* detailSign = window.findChild<QToolButton*>(QStringLiteral("detailSign"));
    QVERIFY(detailSign && detailSign->isVisible());
    QCOMPARE(detailSign->text(), QStringLiteral("3"));
    QCOMPARE(detailSign->iconSize(), QSize(24, 24));
    QCOMPARE(window.findChild<QToolButton*>(QStringLiteral("logSign"))->iconSize(), QSize(24, 24));
    // At the deepest level, More detail is greyed out and does nothing
    QCOMPARE(view->map()->detailLevel(), 3);
    QVERIFY(!window.moreDetailAction->isEnabled());
    window.moreDetailAction->setEnabled(true);  // even when asked, it stays at the deepest level
    window.moreDetailAction->trigger();
    QCOMPARE(view->map()->detailLevel(), 3);
    // So the first Less detail changes the picture at once, and the status bar follows
    window.lessDetailAction->trigger();
    QCOMPARE(view->map()->detailLevel(), 2);
    QCOMPARE(detailSign->text(), QStringLiteral("2"));
    QVERIFY(window.moreDetailAction->isEnabled());
    // A shallower focus brings the level down to what it holds
    const FileTree& tree = *view->scanner()->tree();
    view->zoomInto(nodeNamed(tree, QStringLiteral("photos")));
    view->zoomInto(nodeNamed(tree, QStringLiteral("2024")));
    QCOMPARE(view->map()->detailLevel(), 1);
    QCOMPARE(detailSign->text(), QStringLiteral("1"));
    QVERIFY(!window.moreDetailAction->isEnabled());
    // A deep folder removed on the disk takes its level with it at once
    window.homeAction->trigger();
    window.moreDetailAction->trigger();
    window.moreDetailAction->trigger();
    QCOMPARE(view->map()->detailLevel(), 3);
    QTRY_VERIFY_WITH_TIMEOUT(view->scanner()->isWatched(nodeNamed(tree, QStringLiteral("2024"))), 5000);
    QVERIFY(QDir(place.filePath(QStringLiteral("photos/2024"))).removeRecursively());
    QTRY_COMPARE_WITH_TIMEOUT(view->map()->detailLevel(), 2, 5000);
    QCOMPARE(detailSign->text(), QStringLiteral("2"));
    QVERIFY(!window.moreDetailAction->isEnabled());
}

void TestViews::open_containing_folder_asks_the_file_manager_to_select_the_element()
{
    // The file manager is asked for the clicked folder itself; it opens the folder that holds it, with this one selected
    const QDBusMessage message = showItemsMessage(QStringLiteral("/home/someone/photos 2024"));
    QCOMPARE(message.service(), QStringLiteral("org.freedesktop.FileManager1"));
    QCOMPARE(message.path(), QStringLiteral("/org/freedesktop/FileManager1"));
    QCOMPARE(message.interface(), QStringLiteral("org.freedesktop.FileManager1"));
    QCOMPARE(message.member(), QStringLiteral("ShowItems"));
    QCOMPARE(message.arguments().size(), 2);
    QCOMPARE(message.arguments().at(0).toStringList(),
             QStringList{QStringLiteral("file:///home/someone/photos%202024")});
}

void TestViews::every_icon_is_our_own_and_shows_without_a_desktop_theme()
{
    // The test platform has no icon theme, as root has none: every icon must still be there
    QTemporaryDir place;
    makePlace(place);
    AppSettings settings;
    MainWindow window;
    ViewManager views(&window, settings);
    window.show();
    ViewWindow* view = views.openView(place.path());
    waitUntilReady(view);
    for (const char* sign : {"logSign", "detailSign"})
        QVERIFY2(!window.findChild<QToolButton*>(QLatin1String(sign))->icon().isNull(), sign);
    QVERIFY(!window.logConsole()->trashAction->icon().isNull());
    QVERIFY(!window.logConsole()->dismissAction->icon().isNull());
    SettingsDialog dialog(settings);
    for (int tab = 0; tab < dialog.tabs()->count(); ++tab)
        QVERIFY2(!dialog.tabs()->tabIcon(tab).isNull(), qPrintable(dialog.tabs()->tabText(tab)));
    QMenu menu;
    view->fillMenu(menu, nodeNamed(*view->scanner()->tree(), QStringLiteral("notes.txt")));
    for (const char* item : {"Copy", "Cut", "Rename...", "Move to Trash", "Properties"}) {
        bool found = false;
        for (QAction* action : menu.actions())
            if (action->text() == QLatin1String(item)) {
                QVERIFY2(!action->icon().isNull(), item);
                found = true;
            }
        QVERIFY2(found, item);
    }
    ExportWindow exporter(*view->scanner()->tree(), view->map()->focus(), nullptr);
    const QList<QAction*> tools = exporter.findChild<QToolBar*>()->actions();
    QVERIFY(!tools.isEmpty());
    for (QAction* action : tools)
        if (!action->isSeparator() && !action->text().isEmpty() && !qobject_cast<QWidgetAction*>(action))
            QVERIFY2(!action->icon().isNull(), qPrintable(action->text()));
    for (QToolButton* button : exporter.findChildren<QToolButton*>())
        if (button->isCheckable())  // Edit configuration
            QVERIFY(!button->icon().isNull());
}

QTEST_MAIN(TestViews)
#include "test_views.moc"
