#include "core/file_tree.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_file_tree.cpp 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release

class TestFileTree : public QObject
{
    Q_OBJECT

private slots:
    void children_add_their_sizes_to_every_folder_above();
    void paths_are_built_from_the_root();
    void removing_children_takes_their_totals_away();
    void tags_and_flags_are_kept_apart();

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

QTEST_GUILESS_MAIN(TestFileTree)
#include "test_file_tree.moc"
