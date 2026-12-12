#include "core/file_tree.h"

#include <QFile>
#include <algorithm>

// --- Version ------------------------------------------------------------
// file_tree.cpp 0.3.24

// --- Version history ----------------------------------------------------
// v0.3.24: Every folder knows how many levels lie below it, for the limit of the detail level
// v0.2.17: A file's sizes, times and attributes brought up to date after a change on the disk
// v0.1.16: Renaming an element
// v0.1.14: Taking one element out of the tree (Move to Trash)
// v0.0.2: Initial release

FileTree::FileTree(const EntryData& root)
{
    m_nodes.push_back(makeNode(root));
}

Node FileTree::makeNode(const EntryData& entry)
{
    Node node;
    node.name = m_names.store(entry.name);
    node.nameLength = static_cast<quint16>(std::min<qsizetype>(entry.name.size(), 0xffff));
    node.flags = entry.flags;
    node.size = entry.size;
    node.diskSize = entry.diskSize;
    node.modifyTime = entry.modifyTime;
    node.accessTime = entry.accessTime;
    node.createTime = entry.createTime;
    return node;
}

QByteArray FileTree::nameBytes(NodeIndex index) const
{
    const Node& item = m_nodes[index];
    return QByteArray(item.name, item.nameLength);
}

QString FileTree::name(NodeIndex index) const
{
    return QFile::decodeName(nameBytes(index));
}

QByteArray FileTree::pathBytes(NodeIndex index) const
{
    std::vector<NodeIndex> chain;
    for (NodeIndex step = index; step != noNode; step = m_nodes[step].parent)
        chain.push_back(step);
    QByteArray path;
    for (auto step = chain.rbegin(); step != chain.rend(); ++step) {
        if (!path.isEmpty() && !path.endsWith('/'))
            path += '/';
        path += nameBytes(*step);
    }
    return path;
}

QString FileTree::path(NodeIndex index) const
{
    return QFile::decodeName(pathBytes(index));
}

std::vector<NodeIndex> FileTree::children(NodeIndex folder) const
{
    std::vector<NodeIndex> result;
    for (NodeIndex child = m_nodes[folder].firstChild; child != noNode; child = m_nodes[child].nextSibling)
        result.push_back(child);
    return result;
}

int FileTree::depthBelow(NodeIndex ancestor, NodeIndex index) const
{
    int depth = 0;
    for (NodeIndex step = index; step != noNode; step = m_nodes[step].parent, ++depth) {
        if (step == ancestor)
            return depth;
    }
    return -1;
}

NodeIndex FileTree::appendChildren(NodeIndex folder, const std::vector<EntryData>& entries)
{
    const NodeIndex first = static_cast<NodeIndex>(m_nodes.size());
    if (entries.empty())
        return first;
    qint64 sizeSum = 0;
    qint64 diskSizeSum = 0;
    qint64 itemSum = 0;
    for (std::size_t position = 0; position < entries.size(); ++position) {
        Node node = makeNode(entries[position]);
        node.parent = folder;
        if (position + 1 < entries.size())
            node.nextSibling = first + static_cast<NodeIndex>(position) + 1;
        sizeSum += node.size;
        diskSizeSum += node.diskSize;
        itemSum += 1 + node.itemCount;
        m_nodes.push_back(node);
    }
    // Link the new children after the last existing one
    Node& parent = m_nodes[folder];
    if (parent.firstChild == noNode) {
        parent.firstChild = first;
    } else {
        NodeIndex last = parent.firstChild;
        while (m_nodes[last].nextSibling != noNode)
            last = m_nodes[last].nextSibling;
        m_nodes[last].nextSibling = first;
    }
    addToTotals(folder, sizeSum, diskSizeSum, itemSum);
    raiseLevels(folder, 1);
    return first;
}

void FileTree::raiseLevels(NodeIndex folder, int levels)
{
    // Up the parents while the new depth is deeper than what they knew; stops at the first that already knew it
    for (NodeIndex index = folder; index != noNode && m_nodes[index].levelsBelow < levels; index = m_nodes[index].parent) {
        m_nodes[index].levelsBelow = static_cast<quint16>(std::min(levels, 0xffff));
        ++levels;
    }
}

void FileTree::recountLevels(NodeIndex folder)
{
    // After a removal: each parent counts its children again, while its depth changes
    for (NodeIndex index = folder; index != noNode; index = m_nodes[index].parent) {
        int levels = 0;
        for (NodeIndex child = m_nodes[index].firstChild; child != noNode; child = m_nodes[child].nextSibling)
            levels = std::max(levels, 1 + m_nodes[child].levelsBelow);
        levels = std::min(levels, 0xffff);
        if (levels == m_nodes[index].levelsBelow)
            return;
        m_nodes[index].levelsBelow = static_cast<quint16>(levels);
    }
}

void FileTree::addToTotals(NodeIndex index, qint64 sizeChange, qint64 diskSizeChange, qint64 itemCountChange)
{
    for (NodeIndex step = index; step != noNode; step = m_nodes[step].parent) {
        Node& item = m_nodes[step];
        item.size += sizeChange;
        item.diskSize += diskSizeChange;
        item.itemCount = static_cast<quint32>(static_cast<qint64>(item.itemCount) + itemCountChange);
    }
    ++m_revision;
}

void FileTree::removeChildren(NodeIndex folder)
{
    qint64 sizeSum = 0;
    qint64 diskSizeSum = 0;
    for (NodeIndex child = m_nodes[folder].firstChild; child != noNode; child = m_nodes[child].nextSibling) {
        sizeSum += m_nodes[child].size;
        diskSizeSum += m_nodes[child].diskSize;
    }
    const qint64 items = m_nodes[folder].itemCount;
    m_nodes[folder].firstChild = noNode;
    addToTotals(folder, -sizeSum, -diskSizeSum, -items);
    recountLevels(folder);
}

void FileTree::setFlags(NodeIndex index, quint16 flags, bool on)
{
    if (on)
        m_nodes[index].flags |= flags;
    else
        m_nodes[index].flags &= static_cast<quint16>(~flags);
    ++m_revision;
}

void FileTree::removeNode(NodeIndex index)
{
    const NodeIndex parent = m_nodes[index].parent;
    if (parent == noNode)
        return;
    // Unlink it from its folder's list of children
    if (m_nodes[parent].firstChild == index) {
        m_nodes[parent].firstChild = m_nodes[index].nextSibling;
    } else {
        for (NodeIndex child = m_nodes[parent].firstChild; child != noNode; child = m_nodes[child].nextSibling) {
            if (m_nodes[child].nextSibling == index) {
                m_nodes[child].nextSibling = m_nodes[index].nextSibling;
                break;
            }
        }
    }
    const Node& item = m_nodes[index];
    addToTotals(parent, -item.size, -item.diskSize, -(static_cast<qint64>(item.itemCount) + 1));
    recountLevels(parent);
}

void FileTree::setName(NodeIndex index, const QByteArray& name)
{
    Node& item = m_nodes[index];
    item.name = m_names.store(name);
    item.nameLength = static_cast<quint16>(std::min<qsizetype>(name.size(), 0xffff));
    ++m_revision;
}

void FileTree::updateEntry(NodeIndex index, const EntryData& entry)
{
    constexpr quint16 fromDisk = NodeFlag::hidden | NodeFlag::readOnly | NodeFlag::executable | NodeFlag::symbolicLink;
    Node& item = m_nodes[index];
    const qint64 sizeChange = entry.size - item.size;
    const qint64 diskSizeChange = entry.diskSize - item.diskSize;
    item.flags = static_cast<quint16>((item.flags & ~fromDisk) | (entry.flags & fromDisk));
    item.modifyTime = entry.modifyTime;
    item.accessTime = entry.accessTime;
    item.createTime = entry.createTime;
    addToTotals(index, sizeChange, diskSizeChange, 0);
}

void FileTree::setTag(NodeIndex index, int tag)
{
    Node& item = m_nodes[index];
    item.flags = static_cast<quint16>((item.flags & ~NodeFlag::tagMask) | ((tag & 0x7) << NodeFlag::tagShift));
    ++m_revision;
}
