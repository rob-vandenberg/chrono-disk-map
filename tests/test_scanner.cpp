#include "core/partition_space.h"
#include "core/folder_reader.h"
#include "core/scanner.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QFileInfo>
#include <QTest>
#include <unistd.h>

// --- Version ------------------------------------------------------------
// test_scanner.cpp 0.3.23

// --- Version history ----------------------------------------------------
// v0.3.23: A refusal of a folder of root is expected; one of an own folder is not
// v0.2.17: File system changes detection
// v0.0.12: The progress of a partition's scan; a plain folder's is unknown
// v0.0.4: Initial release: the scan of SPECIFICATION.md chapter 4

class TestScanner : public QObject
{
    Q_OBJECT

private slots:
    void the_scan_adds_up_every_file_below_the_start_place();
    void a_hard_link_is_counted_once();
    void a_symbolic_link_is_not_followed();
    void an_unreadable_folder_is_marked_and_logged();
    void a_virtual_file_system_below_is_never_entered();
    void a_folder_scanned_again_is_counted_once();
    void a_place_that_is_no_folder_cannot_be_scanned();
    void a_failed_start_leaves_the_running_scan_alone();
    void a_folder_that_can_be_listed_but_not_entered_is_unreadable();
    void a_refusal_of_a_folder_of_root_is_expected_and_not_logged();
    void a_start_place_that_is_a_symbolic_link_is_scanned();
    void a_partition_scan_knows_its_total_and_a_folder_scan_does_not();
    void changes_on_the_disk_reach_the_tree();
    void a_folder_renamed_outside_the_program_is_found_under_its_new_name();
    void the_limit_on_watches_leaves_a_line_for_the_log();
    void without_changes_detection_nothing_is_watched();

private:
    static void writeFile(const QString& path, int bytes);
    static NodeIndex find(const FileTree& tree, NodeIndex folder, const QString& name);
    static void waitUntilFinished(Scanner& scanner);
    static void waitUntilWatched(Scanner& scanner);
};

void TestScanner::writeFile(const QString& path, int bytes)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(QByteArray(bytes, 'x'));
}

NodeIndex TestScanner::find(const FileTree& tree, NodeIndex folder, const QString& name)
{
    for (NodeIndex child : tree.children(folder)) {
        if (tree.name(child) == name)
            return child;
    }
    return noNode;
}

void TestScanner::waitUntilFinished(Scanner& scanner)
{
    QSignalSpy finished(&scanner, &Scanner::finished);
    if (scanner.isRunning())
        QVERIFY(finished.wait(20000));
}

void TestScanner::the_scan_adds_up_every_file_below_the_start_place()
{
    QTemporaryDir place;
    QDir(place.path()).mkpath(QStringLiteral("a/b/c"));
    writeFile(place.filePath(QStringLiteral("one.txt")), 1000);
    writeFile(place.filePath(QStringLiteral("a/two.txt")), 2000);
    writeFile(place.filePath(QStringLiteral("a/b/c/three.txt")), 3000);
    Scanner scanner(MountTable{});
    QVERIFY(scanner.start(QFile::encodeName(place.path())));
    waitUntilFinished(scanner);
    const FileTree& tree = *scanner.tree();
    QCOMPARE(tree.node(tree.root()).itemCount, quint32(6));
    const NodeIndex a = find(tree, tree.root(), QStringLiteral("a"));
    QVERIFY(a != noNode);
    QVERIFY(tree.node(a).isFolder());
    QVERIFY(tree.node(a).flags & NodeFlag::scanned);
    // The size counts the files' lengths and the folders' own entries
    qint64 folders = 0;
    for (const char* folder : {"", "/a", "/a/b", "/a/b/c"})
        folders += QFileInfo(place.path() + QLatin1String(folder)).size();
    QCOMPARE(tree.node(tree.root()).size, 6000 + folders);
    QVERIFY(tree.node(tree.root()).diskSize >= 6000);
    QCOMPARE(tree.path(find(tree, a, QStringLiteral("two.txt"))), place.filePath(QStringLiteral("a/two.txt")));
}

void TestScanner::a_hard_link_is_counted_once()
{
    QTemporaryDir place;
    QDir(place.path()).mkpath(QStringLiteral("other"));
    writeFile(place.filePath(QStringLiteral("original")), 50000);
    QCOMPARE(::link(QFile::encodeName(place.filePath(QStringLiteral("original"))).constData(),
                    QFile::encodeName(place.filePath(QStringLiteral("other/link"))).constData()), 0);
    QCOMPARE(::link(QFile::encodeName(place.filePath(QStringLiteral("original"))).constData(),
                    QFile::encodeName(place.filePath(QStringLiteral("second"))).constData()), 0);
    Scanner scanner(MountTable{});
    QVERIFY(scanner.start(QFile::encodeName(place.path())));
    waitUntilFinished(scanner);
    const FileTree& tree = *scanner.tree();
    const NodeIndex other = find(tree, tree.root(), QStringLiteral("other"));
    qint64 counted = tree.node(find(tree, tree.root(), QStringLiteral("original"))).size
                     + tree.node(find(tree, tree.root(), QStringLiteral("second"))).size
                     + tree.node(find(tree, other, QStringLiteral("link"))).size;
    QCOMPARE(counted, qint64(50000));
}

void TestScanner::a_symbolic_link_is_not_followed()
{
    QTemporaryDir place;
    QTemporaryDir elsewhere;
    writeFile(elsewhere.filePath(QStringLiteral("big")), 100000);
    QVERIFY(QFile::link(elsewhere.path(), place.filePath(QStringLiteral("shortcut"))));
    Scanner scanner(MountTable{});
    QVERIFY(scanner.start(QFile::encodeName(place.path())));
    waitUntilFinished(scanner);
    const FileTree& tree = *scanner.tree();
    const NodeIndex shortcut = find(tree, tree.root(), QStringLiteral("shortcut"));
    QVERIFY(shortcut != noNode);
    QVERIFY(tree.node(shortcut).flags & NodeFlag::symbolicLink);
    QVERIFY(!tree.node(shortcut).isFolder());
    QVERIFY(tree.node(tree.root()).size < 100000);
}

void TestScanner::an_unreadable_folder_is_marked_and_logged()
{
    if (geteuid() == 0)
        QSKIP("the administrator can read every folder");
    QTemporaryDir place;
    QDir(place.path()).mkpath(QStringLiteral("locked"));
    writeFile(place.filePath(QStringLiteral("locked/secret")), 10);
    QFile::setPermissions(place.filePath(QStringLiteral("locked")), QFileDevice::Permissions());
    Scanner scanner(MountTable{});
    QSignalSpy warnings(&scanner, &Scanner::warning);
    QVERIFY(scanner.start(QFile::encodeName(place.path())));
    waitUntilFinished(scanner);
    QFile::setPermissions(place.filePath(QStringLiteral("locked")), QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                                                         | QFileDevice::ExeOwner);
    const FileTree& tree = *scanner.tree();
    const NodeIndex locked = find(tree, tree.root(), QStringLiteral("locked"));
    QVERIFY(tree.node(locked).flags & NodeFlag::unreadable);
    QCOMPARE(warnings.count(), 1);
    QVERIFY(warnings.first().first().toString().contains(QStringLiteral("locked")));
}

void TestScanner::a_virtual_file_system_below_is_never_entered()
{
    QTemporaryDir place;
    QDir(place.path()).mkpath(QStringLiteral("virtual"));
    writeFile(place.filePath(QStringLiteral("virtual/inside")), 70000);
    // The scan's mount table says a memory file system is mounted on "virtual"
    const QByteArray table = "30 1 0:30 / " + QFile::encodeName(place.filePath(QStringLiteral("virtual")))
                             + " rw - tmpfs tmpfs rw\n";
    Scanner scanner(MountTable::fromMountInfo(table));
    QVERIFY(scanner.start(QFile::encodeName(place.path())));
    waitUntilFinished(scanner);
    const FileTree& tree = *scanner.tree();
    const NodeIndex folder = find(tree, tree.root(), QStringLiteral("virtual"));
    QVERIFY(tree.node(folder).flags & NodeFlag::notEntered);
    QCOMPARE(tree.node(folder).size, qint64(0));
    QVERIFY(tree.children(folder).empty());
}

void TestScanner::a_folder_scanned_again_is_counted_once()
{
    QTemporaryDir place;
    QDir(place.path()).mkpath(QStringLiteral("a"));
    writeFile(place.filePath(QStringLiteral("a/one")), 1000);
    Scanner scanner(MountTable{});
    QVERIFY(scanner.start(QFile::encodeName(place.path())));
    waitUntilFinished(scanner);
    FileTree& tree = *scanner.tree();
    const qint64 before = tree.node(tree.root()).size;
    const NodeIndex a = find(tree, tree.root(), QStringLiteral("a"));
    writeFile(place.filePath(QStringLiteral("a/two")), 500);
    scanner.rescan(a);
    scanner.rescan(a);  // twice at once: the first reading is ignored
    waitUntilFinished(scanner);
    QCOMPARE(tree.children(a).size(), std::size_t(2));
    QCOMPARE(tree.node(tree.root()).size, before + 500);
}

void TestScanner::a_place_that_is_no_folder_cannot_be_scanned()
{
    QTemporaryDir place;
    writeFile(place.filePath(QStringLiteral("file")), 10);
    Scanner scanner(MountTable{});
    QString error;
    QVERIFY(!scanner.start(QFile::encodeName(place.filePath(QStringLiteral("file"))), &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!scanner.start(QFile::encodeName(place.filePath(QStringLiteral("missing"))), &error));
    QVERIFY(!error.isEmpty());
}

void TestScanner::a_folder_that_can_be_listed_but_not_entered_is_unreadable()
{
    if (geteuid() == 0)
        QSKIP("the administrator can enter every folder");
    QTemporaryDir place;
    QDir(place.path()).mkpath(QStringLiteral("listonly"));
    writeFile(place.filePath(QStringLiteral("listonly/inside")), 10);
    QFile::setPermissions(place.filePath(QStringLiteral("listonly")), QFileDevice::ReadOwner);
    Scanner scanner(MountTable{});
    QVERIFY(scanner.start(QFile::encodeName(place.path())));
    waitUntilFinished(scanner);
    QFile::setPermissions(place.filePath(QStringLiteral("listonly")), QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                                                           | QFileDevice::ExeOwner);
    const FileTree& tree = *scanner.tree();
    QVERIFY(tree.node(find(tree, tree.root(), QStringLiteral("listonly"))).flags & NodeFlag::unreadable);
    QCOMPARE(scanner.warnings().size(), qsizetype(1));
}

void TestScanner::a_refusal_of_a_folder_of_root_is_expected_and_not_logged()
{
    // /root belongs to root and is closed to everyone else on every Linux system
    if (geteuid() == 0 || access("/root", R_OK) == 0 || !QFileInfo::exists(QStringLiteral("/root")))
        QSKIP("/root can be read here");
    const FolderListing listing = readFolder(noNode, QByteArrayLiteral("/root"), MountTable{}, false);
    QVERIFY(listing.unreadable);
    QVERIFY(listing.refusalExpected);
    // A refusal of one's own folder is news, and stays logged
    QTemporaryDir place;
    QDir(place.path()).mkpath(QStringLiteral("locked"));
    QFile::setPermissions(place.filePath(QStringLiteral("locked")), QFileDevice::Permissions());
    const FolderListing own = readFolder(noNode, QFile::encodeName(place.filePath(QStringLiteral("locked"))), MountTable{}, false);
    QFile::setPermissions(place.filePath(QStringLiteral("locked")), QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                                                         | QFileDevice::ExeOwner);
    QVERIFY(own.unreadable);
    QVERIFY(!own.refusalExpected);
}

void TestScanner::a_failed_start_leaves_the_running_scan_alone()
{
    QTemporaryDir place;
    QDir(place.path()).mkpath(QStringLiteral("a/b"));
    Scanner scanner(MountTable{});
    QVERIFY(scanner.start(QFile::encodeName(place.path())));
    FileTree* tree = scanner.tree();
    QVERIFY(!scanner.start(QFile::encodeName(place.filePath(QStringLiteral("missing")))));
    QCOMPARE(scanner.tree(), tree);
    waitUntilFinished(scanner);
    QCOMPARE(tree->node(tree->root()).itemCount, quint32(2));
}

void TestScanner::a_start_place_that_is_a_symbolic_link_is_scanned()
{
    QTemporaryDir real;
    QTemporaryDir place;
    writeFile(real.filePath(QStringLiteral("file")), 3000);
    const QString link = place.filePath(QStringLiteral("link"));
    QVERIFY(QFile::link(real.path(), link));
    Scanner scanner(MountTable{});
    QVERIFY(scanner.start(QFile::encodeName(link)));
    waitUntilFinished(scanner);
    const FileTree& tree = *scanner.tree();
    QVERIFY(!(tree.node(tree.root()).flags & NodeFlag::unreadable));
    QCOMPARE(tree.node(tree.root()).itemCount, quint32(1));
    QVERIFY(scanner.warnings().isEmpty());
}

void TestScanner::a_partition_scan_knows_its_total_and_a_folder_scan_does_not()
{
    QTemporaryDir place;
    QDir(place.path()).mkpath(QStringLiteral("inner"));
    writeFile(place.filePath(QStringLiteral("inner/data")), 5000);
    // A plain folder: no total, no share
    Scanner folderScan(MountTable{});
    QVERIFY(folderScan.start(QFile::encodeName(place.path())));
    QCOMPARE(folderScan.expectedSize(), qint64(0));
    QCOMPARE(folderScan.progress(), -1.0);
    waitUntilFinished(folderScan);
    // The scan's mount table says the place is a real partition, and so is "inner" below it, from another device:
    // the total is the used space of both, as the system reports it for their places
    const QByteArray table = "30 1 8:1 / " + QFile::encodeName(place.path()) + " rw - ext4 /dev/sdy1 rw\n"
                             + "31 30 8:2 / " + QFile::encodeName(place.filePath(QStringLiteral("inner")))
                             + " rw - ext4 /dev/sdy2 rw\n";
    Scanner partitionScan(MountTable::fromMountInfo(table));
    QVERIFY(partitionScan.start(QFile::encodeName(place.path())));
    const qint64 used = partitionSpace(QFile::encodeName(place.path())).used;
    QCOMPARE(partitionScan.expectedSize(), 2 * used);
    QVERIFY(partitionScan.progress() >= 0 && partitionScan.progress() <= 0.99);
    waitUntilFinished(partitionScan);
    QCOMPARE(partitionScan.progress(), 1.0);
}

void TestScanner::waitUntilWatched(Scanner& scanner)
{
    waitUntilFinished(scanner);
    QTRY_VERIFY_WITH_TIMEOUT(scanner.isWatched(scanner.tree()->root()), 5000);
}

void TestScanner::changes_on_the_disk_reach_the_tree()
{
    QTemporaryDir place;
    QDir(place.path()).mkpath(QStringLiteral("a"));
    writeFile(place.filePath(QStringLiteral("a/old.txt")), 1000);
    writeFile(place.filePath(QStringLiteral("gone.txt")), 500);
    Scanner scanner(MountTable{});
    QVERIFY(scanner.start(QFile::encodeName(place.path())));
    waitUntilWatched(scanner);
    const FileTree& tree = *scanner.tree();
    const NodeIndex a = find(tree, tree.root(), QStringLiteral("a"));
    QTRY_VERIFY_WITH_TIMEOUT(scanner.isWatched(a), 5000);
    const qint64 before = tree.node(tree.root()).size;
    QSignalSpy applied(&scanner, &Scanner::changesApplied);
    QSignalSpy notices(&scanner, &Scanner::notice);
    // A file grows, one is created in a folder below, one is removed
    writeFile(place.filePath(QStringLiteral("a/old.txt")), 4000);
    writeFile(place.filePath(QStringLiteral("a/new.txt")), 2000);
    QVERIFY(QFile::remove(place.filePath(QStringLiteral("gone.txt"))));
    QTRY_COMPARE_WITH_TIMEOUT(tree.node(tree.root()).size, before + 3000 + 2000 - 500, 5000);
    QCOMPARE(tree.node(find(tree, a, QStringLiteral("old.txt"))).size, 4000);
    QVERIFY(find(tree, a, QStringLiteral("new.txt")) != noNode);
    QCOMPARE(find(tree, tree.root(), QStringLiteral("gone.txt")), noNode);
    QCOMPARE(tree.node(tree.root()).itemCount, quint32(3));
    QVERIFY(!applied.isEmpty());
    QVERIFY(notices.count() >= 1);
    QVERIFY(notices.first().first().toString().contains(QStringLiteral("gone.txt")));
    QVERIFY(!scanner.isScanning());  // reading changes is no scan
}

void TestScanner::a_folder_renamed_outside_the_program_is_found_under_its_new_name()
{
    QTemporaryDir place;
    QDir(place.path()).mkpath(QStringLiteral("old/deeper"));
    writeFile(place.filePath(QStringLiteral("old/deeper/file.txt")), 3000);
    Scanner scanner(MountTable{});
    QVERIFY(scanner.start(QFile::encodeName(place.path())));
    waitUntilWatched(scanner);
    const FileTree& tree = *scanner.tree();
    const qint64 before = tree.node(tree.root()).size;
    QVERIFY(QDir(place.path()).rename(QStringLiteral("old"), QStringLiteral("new")));
    QTRY_VERIFY_WITH_TIMEOUT(find(tree, tree.root(), QStringLiteral("new")) != noNode, 5000);
    QCOMPARE(find(tree, tree.root(), QStringLiteral("old")), noNode);
    // The new folder is read with everything below it, and watched in turn
    QTRY_COMPARE_WITH_TIMEOUT(tree.node(tree.root()).size, before, 5000);
    const NodeIndex renamed = find(tree, tree.root(), QStringLiteral("new"));
    QVERIFY(find(tree, find(tree, renamed, QStringLiteral("deeper")), QStringLiteral("file.txt")) != noNode);
    QTRY_VERIFY_WITH_TIMEOUT(scanner.isWatched(renamed), 5000);
}

void TestScanner::the_limit_on_watches_leaves_a_line_for_the_log()
{
    QTemporaryDir place;
    for (const char* folder : {"a", "b", "c", "d"})
        QDir(place.path()).mkpath(QLatin1String(folder));
    Scanner scanner(MountTable{});
    scanner.setWatchLimit(2);
    QSignalSpy notices(&scanner, &Scanner::notice);
    QVERIFY(scanner.start(QFile::encodeName(place.path())));
    waitUntilFinished(scanner);
    QTRY_COMPARE_WITH_TIMEOUT(notices.count(), 1, 5000);
    QVERIFY(notices.first().first().toString().contains(QStringLiteral("limit")));
    QVERIFY(scanner.isWatched(scanner.tree()->root()));  // what is watched keeps working
}

void TestScanner::without_changes_detection_nothing_is_watched()
{
    QTemporaryDir place;
    writeFile(place.filePath(QStringLiteral("one.txt")), 100);
    Scanner scanner(MountTable{});
    scanner.setChangesDetection(false);
    QVERIFY(scanner.start(QFile::encodeName(place.path())));
    waitUntilFinished(scanner);
    QTest::qWait(100);
    QVERIFY(!scanner.isWatched(scanner.tree()->root()));
    writeFile(place.filePath(QStringLiteral("two.txt")), 100);
    QTest::qWait(500);
    QCOMPARE(find(*scanner.tree(), scanner.tree()->root(), QStringLiteral("two.txt")), noNode);
    // Turned on again, it watches what was scanned
    scanner.setChangesDetection(true);
    QTRY_VERIFY_WITH_TIMEOUT(scanner.isWatched(scanner.tree()->root()), 5000);
}

QTEST_GUILESS_MAIN(TestScanner)
#include "test_scanner.moc"
