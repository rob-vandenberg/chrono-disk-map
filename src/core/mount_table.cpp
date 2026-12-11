#include "core/mount_table.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSet>
#include <algorithm>

// --- Version ------------------------------------------------------------
// mount_table.cpp 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: Initial release

namespace {

bool isDiskFileSystem(const QString& type)
{
    static const QSet<QString> types = {
        QStringLiteral("ext2"), QStringLiteral("ext3"), QStringLiteral("ext4"), QStringLiteral("btrfs"),
        QStringLiteral("xfs"), QStringLiteral("f2fs"), QStringLiteral("jfs"), QStringLiteral("reiserfs"),
        QStringLiteral("zfs"), QStringLiteral("vfat"), QStringLiteral("exfat"), QStringLiteral("ntfs"),
        QStringLiteral("ntfs3"), QStringLiteral("fuseblk"), QStringLiteral("hfsplus"), QStringLiteral("iso9660"),
        QStringLiteral("udf")};
    return types.contains(type);
}

QString readSmallFile(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromLatin1(file.readAll()).trimmed();
}

// The labels of the system's file systems, by the device they are on ("/dev/sda1").
QHash<QString, QString> readLabels()
{
    QHash<QString, QString> labels;
    QDir folder(QStringLiteral("/dev/disk/by-label"));
    const QFileInfoList links = folder.entryInfoList(QDir::Files | QDir::System | QDir::NoDotAndDotDot);
    for (const QFileInfo& link : links)
        labels.insert(link.canonicalFilePath(), unescapeLabel(QFile::encodeName(link.fileName())));
    return labels;
}

PartitionKind kindOf(const Mount& mount, const QString& device)
{
    if (mount.fileSystemType == QLatin1String("iso9660") || mount.fileSystemType == QLatin1String("udf"))
        return PartitionKind::optical;
    const QString block = QFileInfo(device).fileName();
    if (block.isEmpty())
        return PartitionKind::hardDisk;
    // A partition's own folder in /sys/class/block lies inside the folder of its disk
    QString disk = QStringLiteral("/sys/class/block/") + block;
    if (QFileInfo::exists(disk + QStringLiteral("/partition")))
        disk = QFileInfo(disk).canonicalFilePath() + QStringLiteral("/..");
    if (block.startsWith(QLatin1String("sr")))
        return PartitionKind::optical;
    if (readSmallFile(disk + QStringLiteral("/removable")) == QLatin1String("1"))
        return PartitionKind::removable;
    if (QFileInfo(disk + QStringLiteral("/device")).canonicalFilePath().contains(QLatin1String("/usb")))
        return PartitionKind::removable;
    if (readSmallFile(disk + QStringLiteral("/queue/rotational")) == QLatin1String("0"))
        return PartitionKind::solidState;
    return PartitionKind::hardDisk;
}

}  // namespace

QByteArray unescapeMountField(const QByteArray& field)
{
    QByteArray result;
    result.reserve(field.size());
    for (qsizetype index = 0; index < field.size(); ++index) {
        const char character = field[index];
        if (character == '\\' && index + 3 < field.size()) {
            const QByteArray digits = field.mid(index + 1, 3);
            bool ok = false;
            const int value = digits.toInt(&ok, 8);
            if (ok && digits.size() == 3) {
                result += static_cast<char>(value);
                index += 3;
                continue;
            }
        }
        result += character;
    }
    return result;
}

QString unescapeLabel(const QByteArray& name)
{
    QByteArray result;
    for (qsizetype index = 0; index < name.size(); ++index) {
        if (name[index] == '\\' && index + 3 < name.size() && name[index + 1] == 'x') {
            bool ok = false;
            const int value = name.mid(index + 2, 2).toInt(&ok, 16);
            if (ok) {
                result += static_cast<char>(value);
                index += 3;
                continue;
            }
        }
        result += name[index];
    }
    return QString::fromUtf8(result);
}

bool isRealDiskPartition(const Mount& mount)
{
    if (!isDiskFileSystem(mount.fileSystemType))
        return false;
    if (mount.fileSystemType == QLatin1String("zfs"))  // a pool's data set: its source is the pool, not a device
        return true;
    return mount.source.startsWith("/dev/");
}

MountTable MountTable::fromMountInfo(const QByteArray& text)
{
    // A line: id parent major:minor root mount-point options [optional fields...] - type source super-options
    MountTable table;
    const QList<QByteArray> lines = text.split('\n');
    for (const QByteArray& line : lines) {
        const QList<QByteArray> fields = line.split(' ');
        const qsizetype separator = fields.indexOf(QByteArray("-"));
        if (fields.size() < 5 || separator < 6 || separator + 2 >= fields.size())
            continue;
        Mount mount;
        mount.mountPoint = unescapeMountField(fields[4]);
        mount.fileSystemType = QString::fromUtf8(fields[separator + 1]);
        mount.source = unescapeMountField(fields[separator + 2]);
        table.m_mounts.push_back(mount);
    }
    return table;
}

MountTable MountTable::readSystem()
{
    QFile file(QStringLiteral("/proc/self/mountinfo"));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return fromMountInfo(file.readAll());
}

const Mount* MountTable::mountAt(const QByteArray& path) const
{
    // A later mount on the same place hides the earlier one, so the last one counts
    for (auto mount = m_mounts.rbegin(); mount != m_mounts.rend(); ++mount) {
        if (mount->mountPoint == path)
            return &*mount;
    }
    return nullptr;
}

std::vector<Partition> MountTable::realDiskPartitions() const
{
    const QHash<QString, QString> labels = readLabels();
    QSet<QString> devicesOffered;
    QSet<QByteArray> placesOffered;
    std::vector<Partition> partitions;
    for (const Mount& mount : m_mounts) {
        if (!isRealDiskPartition(mount) || placesOffered.contains(mount.mountPoint))
            continue;
        if (mountAt(mount.mountPoint) != &mount)  // hidden by a later mount on the same place
            continue;
        const QString source = QFile::decodeName(mount.source);
        const QString device = source.startsWith(QLatin1String("/dev/")) ? QFileInfo(source).canonicalFilePath()
                                                                        : source;
        const QString deviceKey = device.isEmpty() ? source : device;
        if (devicesOffered.contains(deviceKey))  // one partition mounted at several places: its first only
            continue;
        devicesOffered.insert(deviceKey);
        placesOffered.insert(mount.mountPoint);
        Partition partition;
        partition.mountPoint = mount.mountPoint;
        partition.label = labels.value(device);
        partition.kind = kindOf(mount, device);
        partitions.push_back(partition);
    }
    std::sort(partitions.begin(), partitions.end(),
              [](const Partition& left, const Partition& right) { return left.mountPoint < right.mountPoint; });
    return partitions;
}
