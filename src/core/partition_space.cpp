#include "core/partition_space.h"

#include <sys/statvfs.h>

// --- Version ------------------------------------------------------------
// partition_space.cpp 0.0.10

// --- Version history ----------------------------------------------------
// v0.0.10: Initial release

PartitionSpace partitionSpace(const QByteArray& path)
{
    PartitionSpace space;
    struct statvfs status {};
    if (statvfs(path.constData(), &status) != 0)
        return space;
    const qint64 unit = static_cast<qint64>(status.f_frsize ? status.f_frsize : status.f_bsize);
    space.known = true;
    space.free = static_cast<qint64>(status.f_bfree) * unit;
    space.used = static_cast<qint64>(status.f_blocks - status.f_bfree) * unit;
    return space;
}
