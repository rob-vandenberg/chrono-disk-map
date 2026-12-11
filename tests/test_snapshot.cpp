#include "core/file_tree.h"
#include "core/snapshot.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_snapshot.cpp 0.2.19

// --- Version history ----------------------------------------------------
// v0.2.19: Initial release

// Snapshots (SPECIFICATION.md 13.2): what is written comes back the same; what is no snapshot is refused
class TestSnapshot : public QObject
{
    Q_OBJECT

private slots:
    void a_snapshot_comes_back_as_it_was_written();
    void a_snapshot_of_a_focus_holds_only_what_is_below_it();
    void a_damaged_or_foreign_file_is_refused();

private:
    static FileTree makeTree();
    static NodeIndex find(const FileTree& tree, const QString& name);
    static void compareBelow(const FileTree& first, NodeIndex a, const FileTree& second, NodeIndex b);
};

FileTree TestSnapshot::makeTree()
{
    auto entry = [](const char* name, qint64 size, bool folder, int tag = 0) {
        EntryData data;
        data.name = name;
        data.size = size;
        data.diskSize = size + 4096;
        data.flags = static_cast<quint16>((folder ? NodeFlag::folder | NodeFlag::scanned : NodeFlag::readOnly)
                                          | (tag << NodeFlag::tagShift));
        data.modifyTime = 1700000000;
        data.accessTime = 1700000100;
        data.createTime = 1600000000;
        return data;
    };
    FileTree tree(entry("/home/user", 4096, true));
    tree.appendChildren(tree.root(), {entry("a.txt", 100, false, 2), entry("docs", 4096, true), entry("gone", 50, false)});
    tree.appendChildren(find(tree, QStringLiteral("docs")), {entry("b.pdf", 2000, false), entry("deep", 4096, true, 4)});
    tree.appendChildren(find(tree, QStringLiteral("deep")), {entry("c.bin", 30000, false)});
    // An element taken out of the tree is not kept
    const NodeIndex gone = find(tree, QStringLiteral("gone"));
    tree.setFlags(gone, NodeFlag::removed, true);
    tree.removeNode(gone);
    return tree;
}

NodeIndex TestSnapshot::find(const FileTree& tree, const QString& name)
{
    for (NodeIndex node = 0; node < tree.nodeCount(); ++node)
        if (tree.name(node) == name && !(tree.node(node).flags & NodeFlag::removed))
            return node;
    return noNode;
}

void TestSnapshot::compareBelow(const FileTree& first, NodeIndex a, const FileTree& second, NodeIndex b)
{
    const Node& one = first.node(a);
    const Node& two = second.node(b);
    QCOMPARE(two.size, one.size);
    QCOMPARE(two.diskSize, one.diskSize);
    QCOMPARE(two.itemCount, one.itemCount);
    QCOMPARE(two.flags, one.flags);
    QCOMPARE(two.modifyTime, one.modifyTime);
    QCOMPARE(two.accessTime, one.accessTime);
    QCOMPARE(two.createTime, one.createTime);
    std::vector<NodeIndex> left;
    for (NodeIndex child : first.children(a))
        if (!(first.node(child).flags & NodeFlag::removed))
            left.push_back(child);
    const std::vector<NodeIndex> right = second.children(b);
    QCOMPARE(right.size(), left.size());
    for (std::size_t position = 0; position < left.size(); ++position) {
        QCOMPARE(second.nameBytes(right[position]), first.nameBytes(left[position]));
        compareBelow(first, left[position], second, right[position]);
    }
}

void TestSnapshot::a_snapshot_comes_back_as_it_was_written()
{
    const FileTree tree = makeTree();
    QTemporaryDir place;
    const QString path = place.filePath(QStringLiteral("home.cdmsnap"));
    QString error;
    QVERIFY(writeSnapshot(path, tree, tree.root(), &error));
    QVERIFY(looksLikeSnapshot(path, &error));
    const std::unique_ptr<FileTree> read = readSnapshot(path, &error);
    QVERIFY2(read, qPrintable(error));
    QCOMPARE(read->path(read->root()), QStringLiteral("/home/user"));
    compareBelow(tree, tree.root(), *read, read->root());
    QCOMPARE(find(*read, QStringLiteral("gone")), noNode);
    QCOMPARE(read->node(find(*read, QStringLiteral("deep"))).tag(), 4);
}

void TestSnapshot::a_snapshot_of_a_focus_holds_only_what_is_below_it()
{
    const FileTree tree = makeTree();
    QTemporaryDir place;
    const QString path = place.filePath(QStringLiteral("docs.cdmsnap"));
    const NodeIndex docs = find(tree, QStringLiteral("docs"));
    QVERIFY(writeSnapshot(path, tree, docs, nullptr));
    const std::unique_ptr<FileTree> read = readSnapshot(path, nullptr);
    QVERIFY(read);
    QCOMPARE(read->path(read->root()), QStringLiteral("/home/user/docs"));
    compareBelow(tree, docs, *read, read->root());
    QCOMPARE(find(*read, QStringLiteral("a.txt")), noNode);
}

void TestSnapshot::a_damaged_or_foreign_file_is_refused()
{
    const FileTree tree = makeTree();
    QTemporaryDir place;
    const QString path = place.filePath(QStringLiteral("whole.cdmsnap"));
    QVERIFY(writeSnapshot(path, tree, tree.root(), nullptr));
    QFile whole(path);
    QVERIFY(whole.open(QIODevice::ReadOnly));
    const QByteArray bytes = whole.readAll();
    // Cut short
    QFile cut(place.filePath(QStringLiteral("cut.cdmsnap")));
    QVERIFY(cut.open(QIODevice::WriteOnly));
    cut.write(bytes.left(bytes.size() - 20));
    cut.close();
    QString error;
    QVERIFY(!readSnapshot(cut.fileName(), &error));
    QCOMPARE(error, QStringLiteral("The snapshot is damaged."));
    // Not a snapshot at all
    QFile text(place.filePath(QStringLiteral("notes.cdmsnap")));
    QVERIFY(text.open(QIODevice::WriteOnly));
    text.write("just some notes\n");
    text.close();
    QVERIFY(!looksLikeSnapshot(text.fileName(), &error));
    QCOMPARE(error, QStringLiteral("This is no snapshot of Chrono Disk Map."));
    QVERIFY(!readSnapshot(text.fileName(), &error));
    QVERIFY(!readSnapshot(place.filePath(QStringLiteral("missing.cdmsnap")), &error));
    // A place that cannot be written: refused, nothing left behind
    QVERIFY(!writeSnapshot(place.filePath(QStringLiteral("no/such/folder.cdmsnap")), tree, tree.root(), &error));
    QVERIFY(!error.isEmpty());
}

QTEST_GUILESS_MAIN(TestSnapshot)
#include "test_snapshot.moc"
