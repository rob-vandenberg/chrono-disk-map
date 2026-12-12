#include "core/file_tree.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_file_tree.cpp 0.3.24

// --- Version history ----------------------------------------------------
// v0.3.24: Every folder knows how many levels lie below it
// v0.1.14: Taking one element out of the tree
// v0.0.2: Initial release

class TestFileTree : public QObject
{
    Q_OBJECT

private slots:
    void children_add_their_sizes_to_every_folder_above();
    void paths_are_built_from_the_root();
    void removing_children_takes_their_totals_away();
    void tags_and_flags_are_kept_apart();
    void removing_one_element_unlinks_it_and_takes_its_totals_away();
    void every_folder_knows_how_many_levels_lie_below_it();

private:
    static EntryData entry(const char* name, qint64 size, bool folder = false);
};

EntryData TestFileTree::entry(const char* name, qint64 size, bool folder)
{
    EntryData data;
    data.name = name;
    data.size = size;
    data.diskSize = size + 100;
    data.flags = folder ? NodeFlag::folder : 0;
    return data;
}

void TestFileTree::children_add_their_sizes_to_every_folder_above()
{
    FileTree tree(entry("/home", 0, true));
    const NodeIndex user = tree.appendChildren(tree.root(), {entry("user", 0, true)});
    tree.appendChildren(user, {entry("a.txt", 1000), entry("b.txt", 2000)});
    QCOMPARE(tree.node(user).size, qint64(3000));
    QCOMPARE(tree.node(user).diskSize, qint64(3300));  // its own entry, 100, and its two files
    QCOMPARE(tree.node(user).itemCount, quint32(2));
    QCOMPARE(tree.node(tree.root()).size, qint64(3000));
    QCOMPARE(tree.node(tree.root()).itemCount, quint32(3));
    QCOMPARE(tree.children(user).size(), std::size_t(2));
    QCOMPARE(tree.name(tree.children(user)[1]), QStringLiteral("b.txt"));
}

void TestFileTree::paths_are_built_from_the_root()
{
    FileTree slash(entry("/", 0, true));
    const NodeIndex home = slash.appendChildren(slash.root(), {entry("home", 0, true)});
    QCOMPARE(slash.path(home), QStringLiteral("/home"));
    FileTree data(entry("/mnt/data", 0, true));
    const NodeIndex photos = data.appendChildren(data.root(), {entry("photos", 0, true)});
    const NodeIndex picture = data.appendChildren(photos, {entry("één.jpg", 5)});
    QCOMPARE(data.path(picture), QStringLiteral("/mnt/data/photos/één.jpg"));
    QCOMPARE(data.depthBelow(data.root(), picture), 2);
    QCOMPARE(data.depthBelow(picture, data.root()), -1);
}

void TestFileTree::removing_children_takes_their_totals_away()
{
    FileTree tree(entry("/", 0, true));
    const NodeIndex folder = tree.appendChildren(tree.root(), {entry("folder", 0, true)});
    tree.appendChildren(folder, {entry("a", 10), entry("b", 20)});
    tree.removeChildren(folder);
    QCOMPARE(tree.node(folder).size, qint64(0));
    QCOMPARE(tree.node(folder).itemCount, quint32(0));
    QCOMPARE(tree.node(tree.root()).size, qint64(0));
    QCOMPARE(tree.node(tree.root()).itemCount, quint32(1));
    QVERIFY(tree.children(folder).empty());
}

void TestFileTree::tags_and_flags_are_kept_apart()
{
    FileTree tree(entry("/", 0, true));
    const quint64 before = tree.revision();
    tree.setTag(tree.root(), 3);
    QCOMPARE(tree.node(tree.root()).tag(), 3);
    QVERIFY(tree.node(tree.root()).isFolder());
    tree.setTag(tree.root(), 0);
    QCOMPARE(tree.node(tree.root()).tag(), 0);
    QVERIFY(tree.node(tree.root()).isFolder());
    QVERIFY(tree.revision() > before);
}

void TestFileTree::removing_one_element_unlinks_it_and_takes_its_totals_away()
{
    FileTree tree(entry("/", 0, true));
    const NodeIndex folder = tree.appendChildren(tree.root(), {entry("folder", 0, true)});
    const NodeIndex first = tree.appendChildren(folder, {entry("a", 10), entry("b", 20), entry("c", 30)});
    const qint64 before = tree.node(tree.root()).size;
    const quint32 itemsBefore = tree.node(tree.root()).itemCount;
    tree.removeNode(first + 1);  // from the middle of the list
    QCOMPARE(tree.children(folder), (std::vector<NodeIndex>{first, first + 2}));
    QCOMPARE(tree.node(tree.root()).size, before - 20);
    QCOMPARE(tree.node(tree.root()).itemCount, itemsBefore - 1);
    tree.removeNode(first);  // the first of the list
    QCOMPARE(tree.children(folder), (std::vector<NodeIndex>{first + 2}));
    // A folder goes with everything below it
    const qint64 folderDiskSize = tree.node(folder).diskSize;
    const qint64 rootDiskSize = tree.node(tree.root()).diskSize;
    tree.removeNode(folder);
    QVERIFY(tree.children(tree.root()).empty());
    QCOMPARE(tree.node(tree.root()).diskSize, rootDiskSize - folderDiskSize);
    QCOMPARE(tree.node(tree.root()).itemCount, quint32(0));
}

void TestFileTree::every_folder_knows_how_many_levels_lie_below_it()
{
    FileTree tree(entry("/", 0, true));
    QCOMPARE(tree.node(tree.root()).levelsBelow, quint16(0));  // empty
    const NodeIndex photos = tree.appendChildren(tree.root(), {entry("photos", 0, true), entry("notes.txt", 5)});
    QCOMPARE(tree.node(tree.root()).levelsBelow, quint16(1));
    const NodeIndex year = tree.appendChildren(photos, {entry("2024", 0, true), entry("a.jpg", 5)});
    tree.appendChildren(year, {entry("b.jpg", 5)});
    QCOMPARE(tree.node(year).levelsBelow, quint16(1));
    QCOMPARE(tree.node(photos).levelsBelow, quint16(2));
    QCOMPARE(tree.node(tree.root()).levelsBelow, quint16(3));
    // A folder that goes away takes its depth with it
    tree.removeNode(year);
    QCOMPARE(tree.node(photos).levelsBelow, quint16(1));
    QCOMPARE(tree.node(tree.root()).levelsBelow, quint16(2));
    tree.removeChildren(photos);
    QCOMPARE(tree.node(photos).levelsBelow, quint16(0));
    QCOMPARE(tree.node(tree.root()).levelsBelow, quint16(1));
}

QTEST_GUILESS_MAIN(TestFileTree)
#include "test_file_tree.moc"
