#pragma once

#include "core/name_store.h"

#include <QByteArray>
#include <QString>
#include <QtGlobal>
#include <deque>
#include <vector>

// --- Version ------------------------------------------------------------
// file_tree.h 0.3.24

// --- Version history ----------------------------------------------------
// v0.3.24: Every folder knows how many levels lie below it, for the limit of the detail level
// v0.2.17: A file's sizes, times and attributes brought up to date after a change on the disk
// v0.1.16: Renaming an element
// v0.1.14: Taking one element out of the tree (Move to Trash)
// v0.0.4: The flag of a node taken out of the tree
// v0.0.2: Initial release

using NodeIndex = quint32;
constexpr NodeIndex noNode = 0xffffffffu;

// What is known of one file or folder.
namespace NodeFlag {
constexpr quint16 folder = 1 << 0;
constexpr quint16 mountPoint = 1 << 1;      // the top folder of a real disk partition (drawn in the drive colour)
constexpr quint16 hidden = 1 << 2;          // the name starts with "."
constexpr quint16 readOnly = 1 << 3;        // the user may not write it
constexpr quint16 executable = 1 << 4;
constexpr quint16 symbolicLink = 1 << 5;
constexpr quint16 unreadable = 1 << 6;      // a folder whose content could not be read
constexpr quint16 notEntered = 1 << 7;      // a virtual or network file system, never entered (SPECIFICATION.md 4.5)
constexpr quint16 scanned = 1 << 8;         // a folder whose own content has been read
constexpr quint16 removed = 1 << 9;         // taken out of the tree (a folder scanned again), no longer reachable
constexpr int tagShift = 12;                // bits 12 to 14: the colour tag (0 = none), chapter 9
constexpr quint16 tagMask = 0x7 << tagShift;
}

// One file or folder. Folders hold the totals of everything below them.
struct Node
{
    NodeIndex parent = noNode;
    NodeIndex firstChild = noNode;
    NodeIndex nextSibling = noNode;
    quint32 itemCount = 0;          // a folder: the number of files and folders below it, at every depth
    const char* name = "";          // the name's bytes as the file system gives them; the root holds its full path
    quint16 nameLength = 0;
    quint16 flags = 0;
    quint16 levelsBelow = 0;        // a folder: the levels of entries below it (0: empty, 1: entries without content)
    qint64 size = 0;                // the length in bytes; a folder: the sum below it plus its own entry
    qint64 diskSize = 0;            // the space its blocks take; a folder: the sum below it plus its own entry
    quint32 modifyTime = 0;         // seconds since 1970
    quint32 accessTime = 0;
    quint32 createTime = 0;

    bool isFolder() const { return flags & NodeFlag::folder; }
    int tag() const { return (flags & NodeFlag::tagMask) >> NodeFlag::tagShift; }
};

// What the scan found of one entry, before it is put into the tree.
struct EntryData
{
    QByteArray name;
    quint16 flags = 0;
    qint64 size = 0;
    qint64 diskSize = 0;
    quint32 modifyTime = 0;
    quint32 accessTime = 0;
    quint32 createTime = 0;
};

// The tree of one master scan: every folder and file below its start place. Compact enough for millions of files:
// the nodes live in one deque (they never move) and the names in a NameStore. The tree is changed and read on the
// thread of the user interface only; the scan's worker threads hand their findings to that thread.
class FileTree
{
public:
    explicit FileTree(const EntryData& root);

    NodeIndex root() const { return 0; }
    const Node& node(NodeIndex index) const { return m_nodes[index]; }
    std::size_t nodeCount() const { return m_nodes.size(); }

    QString name(NodeIndex index) const;
    QByteArray nameBytes(NodeIndex index) const;
    QByteArray pathBytes(NodeIndex index) const;
    QString path(NodeIndex index) const;
    std::vector<NodeIndex> children(NodeIndex folder) const;
    int depthBelow(NodeIndex ancestor, NodeIndex index) const;  // -1 when index is not below ancestor

    // Puts entries into a folder, after the children it already has, and adds their sizes and counts to the folder
    // and every folder above it. Returns the index of the first new node; the others follow it.
    NodeIndex appendChildren(NodeIndex folder, const std::vector<EntryData>& entries);
    // Adds to the totals of a node and of every folder above it.
    void addToTotals(NodeIndex index, qint64 sizeChange, qint64 diskSizeChange, qint64 itemCountChange);
    // Takes every child out of a folder (they stay in memory, unreachable) and subtracts their totals.
    void removeChildren(NodeIndex folder);
    // Takes one element out of its folder (it stays in memory, unreachable) and subtracts its totals.
    void removeNode(NodeIndex index);
    // Gives an element a new name (after it was renamed on the disk)
    void setName(NodeIndex index, const QByteArray& name);
    // Brings a file's sizes, times and attributes up to date (the folders above it follow); keeps its tag
    void updateEntry(NodeIndex index, const EntryData& entry);
    void setFlags(NodeIndex index, quint16 flags, bool on);
    void setTag(NodeIndex index, int tag);

    // Rises with every change, so a view knows when to draw again.
    quint64 revision() const { return m_revision; }

private:
    Node makeNode(const EntryData& entry);
    void raiseLevels(NodeIndex folder, int levels);
    void recountLevels(NodeIndex folder);

    std::deque<Node> m_nodes;
    NameStore m_names;
    quint64 m_revision = 0;
};
