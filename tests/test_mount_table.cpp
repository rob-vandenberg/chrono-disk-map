#include "core/mount_table.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_mount_table.cpp 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: Initial release: which mounts are real disk partitions (SPECIFICATION.md 3.1.2)

class TestMountTable : public QObject
{
    Q_OBJECT

private slots:
    void the_mount_table_is_read_with_its_escapes_undone();
    void only_disk_file_systems_on_a_device_are_real_partitions();
    void a_later_mount_on_the_same_place_hides_the_earlier_one();
    void labels_have_their_escapes_undone();
    void the_running_system_offers_its_root_partition();
};

namespace {
const QByteArray sample =
    "22 1 8:1 / / rw,relatime shared:1 - ext4 /dev/sda1 rw\n"
    "23 22 0:21 / /proc rw shared:2 - proc proc rw\n"
    "24 22 0:5 / /dev rw shared:3 - devtmpfs udev rw\n"
    "25 22 0:30 / /tmp rw shared:4 - tmpfs tmpfs rw\n"
    "26 22 8:17 / /mnt/my\\040data rw shared:5 - ext4 /dev/sdb1 rw\n"
    "27 22 7:3 / /snap/core/17 ro shared:6 - squashfs /dev/loop3 ro\n"
    "28 22 0:40 / /mnt/share rw shared:7 - cifs //server/share rw\n"
    "29 22 0:41 / /home/user/cloud rw shared:8 - fuse pcloud rw\n"
    "30 22 8:33 / /media/usb rw shared:9 - fuseblk /dev/sdc1 rw\n"
    "31 22 0:42 / /tank rw shared:10 - zfs tank rw\n";
}

void TestMountTable::the_mount_table_is_read_with_its_escapes_undone()
{
    const MountTable table = MountTable::fromMountInfo(sample);
    QCOMPARE(table.mounts().size(), std::size_t(10));
    QVERIFY(table.mountAt("/mnt/my data") != nullptr);
    QCOMPARE(table.mountAt("/mnt/my data")->fileSystemType, QStringLiteral("ext4"));
    QCOMPARE(table.mountAt("/mnt/my data")->source, QByteArray("/dev/sdb1"));
    QVERIFY(table.mountAt("/mnt") == nullptr);
}

void TestMountTable::only_disk_file_systems_on_a_device_are_real_partitions()
{
    const MountTable table = MountTable::fromMountInfo(sample);
    QStringList real;
    for (const Mount& mount : table.mounts()) {
        if (isRealDiskPartition(mount))
            real << QString::fromUtf8(mount.mountPoint);
    }
    QCOMPARE(real, QStringList({"/", "/mnt/my data", "/media/usb", "/tank"}));
}

void TestMountTable::a_later_mount_on_the_same_place_hides_the_earlier_one()
{
    const MountTable table = MountTable::fromMountInfo("22 1 8:1 / /data rw - ext4 /dev/sda2 rw\n"
                                                       "23 1 0:30 / /data rw - tmpfs tmpfs rw\n");
    QCOMPARE(table.mountAt("/data")->fileSystemType, QStringLiteral("tmpfs"));
}

void TestMountTable::labels_have_their_escapes_undone()
{
    QCOMPARE(unescapeLabel("Kubuntu\\x2026.04\\x20LTS"), QStringLiteral("Kubuntu 26.04 LTS"));
    QCOMPARE(unescapeLabel("plain"), QStringLiteral("plain"));
    QCOMPARE(unescapeMountField("a\\040b\\011c"), QByteArray("a b\tc"));
}

void TestMountTable::the_running_system_offers_its_root_partition()
{
    const MountTable system = MountTable::readSystem();
    const Mount* root = system.mountAt("/");
    if (!root || !isRealDiskPartition(*root))
        QSKIP("\"/\" is no real disk partition here (a container)");
    const std::vector<Partition> partitions = system.realDiskPartitions();
    QVERIFY(!partitions.empty());
    QCOMPARE(partitions.front().mountPoint, QByteArray("/"));
}

QTEST_GUILESS_MAIN(TestMountTable)
#include "test_mount_table.moc"
