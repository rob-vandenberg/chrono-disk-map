#pragma once

#include <QByteArray>
#include <QString>
#include <vector>

// --- Version ------------------------------------------------------------
// mount_table.h 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: Initial release

// One mounted file system, as the system's mount table lists it.
struct Mount
{
    QByteArray mountPoint;      // as bytes, the escapes of the mount table undone
    QString fileSystemType;
    QByteArray source;          // the device ("/dev/sda1") or another source ("tmpfs", a pool name)
};

// What the program counts as a real disk partition (SPECIFICATION.md 3.1.2): a disk file system, on a block device.
bool isRealDiskPartition(const Mount& mount);

// The kinds of partition the start dialog shows with their own icon.
enum class PartitionKind { hardDisk, solidState, removable, optical };

// A real disk partition offered as a start choice.
struct Partition
{
    QByteArray mountPoint;
    QString label;              // the file system label, empty when it has none
    PartitionKind kind = PartitionKind::hardDisk;
};

// The mount table of the system, read from /proc/self/mountinfo, and what the scan and the start dialog need of it.
class MountTable
{
public:
    // Reads the running system's mount table.
    static MountTable readSystem();
    // Reads a mount table from the text of a mountinfo file (used by the tests).
    static MountTable fromMountInfo(const QByteArray& text);

    const std::vector<Mount>& mounts() const { return m_mounts; }
    // The mount whose mount point is exactly this path, or nullptr.
    const Mount* mountAt(const QByteArray& path) const;

    // The real disk partitions, each at its first mount point only, sorted by mount point (SPECIFICATION.md 3.1.1).
    // The labels and kinds are read from the running system.
    std::vector<Partition> realDiskPartitions() const;

private:
    std::vector<Mount> m_mounts;
};

// Undoes the octal escapes of the mount table ("\040" is a space).
QByteArray unescapeMountField(const QByteArray& field);
// Undoes the hexadecimal escapes of a /dev/disk/by-label name ("\x20" is a space).
QString unescapeLabel(const QByteArray& name);
