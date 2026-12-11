#pragma once

#include <QByteArray>
#include <QtGlobal>

// --- Version ------------------------------------------------------------
// partition_space.h 0.0.10

// --- Version history ----------------------------------------------------
// v0.0.10: Initial release

// The space of the partition a folder lies on (SPECIFICATION.md chapter 11).
struct PartitionSpace
{
    bool known = false;
    qint64 free = 0;    // the blocks no file holds
    qint64 used = 0;    // the blocks files hold
};

PartitionSpace partitionSpace(const QByteArray& path);
