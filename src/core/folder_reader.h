#pragma once

#include "core/file_tree.h"

#include <QByteArray>
#include <QString>
#include <vector>

// --- Version ------------------------------------------------------------
// folder_reader.h 0.3.23

// --- Version history ----------------------------------------------------
// v0.3.23: An entry that cannot be looked at is named itself; a refusal that is expected on Linux is marked
// v0.2.17: A listing read again because the folder changed on the disk
// v0.0.4: Initial release

class MountTable;

// What a scan worker read of one folder: its entries, ready for the tree, and what the scan needs to decide on.
struct FolderListing
{
    NodeIndex folder = noNode;
    quint32 generation = 0;              // which reading of the folder this is (a folder can be read again)
    QByteArray path;
    bool refresh = false;                // read again because the folder changed on the disk
    bool unreadable = false;
    QString error;                       // why the folder could not be read
    bool refusalExpected = false;        // refused because it belongs to root or another user: normal on Linux
    // An entry the folder lists but that cannot be looked at (a mount only its owner may open); the folder itself
    // was read
    struct EntryProblem
    {
        QByteArray name;
        QString error;
        bool expected = false;           // a mount, or an entry of root or another user, that refuses us
    };
    std::vector<EntryProblem> entryProblems;
    std::vector<EntryData> entries;
    std::vector<quint64> devices;        // per entry: the device it lies on (for a folder: the one it opens)
    std::vector<quint64> hardLinkKeys;   // per entry: the inode of a file with several links, else 0
    std::vector<bool> isMountPoint;      // per entry: the mount table names its path as a mount point
};

// Reads one folder's entries with their sizes, times and attributes, never following a symbolic link and never
// triggering an automount. Safe to call from any thread; the mount table is only read.
FolderListing readFolder(NodeIndex folder, const QByteArray& path, const MountTable& mounts, bool startPlace);

// The entry of the start place itself, as the root of a tree. Returns false (with the reason) when it cannot be read
// or is no folder.
bool readStartPlace(const QByteArray& path, EntryData& entry, quint64& device, QString& error);

// The device number that statx reports, as one number.
quint64 deviceNumber(unsigned major, unsigned minor);
