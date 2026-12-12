#include "core/snapshot.h"
#include <QCoreApplication>

#include <QDataStream>
#include <QFile>
#include <QSaveFile>
#include <deque>

// --- Version ------------------------------------------------------------
// snapshot.cpp 1.0.29

// --- Version history ----------------------------------------------------
// v1.0.29: The messages a person sees go through the translation call
// v0.2.19: Initial release

namespace {
constexpr quint32 magic = 0x43444d53;  // "CDMS"
constexpr quint32 formatVersion = 1;
// What a snapshot keeps of an element's attributes: never that it was taken out of the tree
constexpr quint16 keptFlags = static_cast<quint16>(~NodeFlag::removed);

// The format: the magic number, the version, the root's entry, then for every folder in the order the folders are
// met (breadth first): the number of its children and their entries. A folder's sizes are those of its own entry; the
// sizes of what it holds are added when it is read, as during a scan.
void writeEntry(QDataStream& out, const QByteArray& name, const Node& node, qint64 size, qint64 diskSize)
{
    out << name << static_cast<quint16>(node.flags & keptFlags) << size << diskSize << node.modifyTime
        << node.accessTime << node.createTime;
}

bool readEntry(QDataStream& in, EntryData& entry)
{
    in >> entry.name >> entry.flags >> entry.size >> entry.diskSize >> entry.modifyTime >> entry.accessTime
        >> entry.createTime;
    entry.flags &= keptFlags;
    return in.status() == QDataStream::Ok;
}

std::vector<NodeIndex> presentChildren(const FileTree& tree, NodeIndex folder)
{
    std::vector<NodeIndex> children;
    for (NodeIndex child = tree.node(folder).firstChild; child != noNode; child = tree.node(child).nextSibling)
        if (!(tree.node(child).flags & NodeFlag::removed))
            children.push_back(child);
    return children;
}

// The sizes of a folder's own entry: its totals less what it holds
QPair<qint64, qint64> ownSizes(const FileTree& tree, NodeIndex index)
{
    const Node& node = tree.node(index);
    qint64 size = node.size;
    qint64 diskSize = node.diskSize;
    if (node.isFolder()) {
        for (NodeIndex child : presentChildren(tree, index)) {
            size -= tree.node(child).size;
            diskSize -= tree.node(child).diskSize;
        }
    }
    return {std::max<qint64>(0, size), std::max<qint64>(0, diskSize)};
}

bool readHeader(QDataStream& in, QString* error)
{
    quint32 readMagic = 0;
    quint32 version = 0;
    in >> readMagic >> version;
    if (in.status() != QDataStream::Ok || readMagic != magic) {
        if (error)
            *error = QCoreApplication::translate("Snapshot", "This is no snapshot of Chrono Disk Map.");
        return false;
    }
    if (version != formatVersion) {
        if (error)
            *error = QCoreApplication::translate("Snapshot", "This snapshot was made by a newer version of Chrono Disk Map.");
        return false;
    }
    return true;
}
}  // namespace

bool writeSnapshot(const QString& path, const FileTree& tree, NodeIndex focus, QString* error)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    QDataStream out(&file);
    out.setVersion(QDataStream::Qt_6_0);
    out << magic << formatVersion;
    const auto [rootSize, rootDiskSize] = ownSizes(tree, focus);
    writeEntry(out, tree.pathBytes(focus), tree.node(focus), rootSize, rootDiskSize);
    std::deque<NodeIndex> folders;
    if (tree.node(focus).isFolder())
        folders.push_back(focus);
    while (!folders.empty()) {
        const NodeIndex folder = folders.front();
        folders.pop_front();
        const std::vector<NodeIndex> children = presentChildren(tree, folder);
        out << static_cast<quint32>(children.size());
        for (NodeIndex child : children) {
            const auto [size, diskSize] = ownSizes(tree, child);
            writeEntry(out, tree.nameBytes(child), tree.node(child), size, diskSize);
            if (tree.node(child).isFolder())
                folders.push_back(child);
        }
    }
    if (out.status() != QDataStream::Ok || !file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

std::unique_ptr<FileTree> readSnapshot(const QString& path, QString* error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return nullptr;
    }
    QDataStream in(&file);
    in.setVersion(QDataStream::Qt_6_0);
    if (!readHeader(in, error))
        return nullptr;
    auto damaged = [error] {
        if (error)
            *error = QCoreApplication::translate("Snapshot", "The snapshot is damaged.");
        return nullptr;
    };
    EntryData root;
    if (!readEntry(in, root) || root.name.isEmpty())
        return damaged();
    auto tree = std::make_unique<FileTree>(root);
    std::deque<NodeIndex> folders;
    if (root.flags & NodeFlag::folder)
        folders.push_back(tree->root());
    std::vector<EntryData> entries;
    while (!folders.empty()) {
        const NodeIndex folder = folders.front();
        folders.pop_front();
        quint32 count = 0;
        in >> count;
        // Each entry takes at least 35 bytes: a count beyond what is left is damage, not a reason to run out of memory
        if (in.status() != QDataStream::Ok || count > (file.bytesAvailable() / 35) + 1)
            return damaged();
        entries.resize(count);
        for (EntryData& entry : entries)
            if (!readEntry(in, entry) || entry.name.isEmpty())
                return damaged();
        const NodeIndex first = tree->appendChildren(folder, entries);
        for (quint32 position = 0; position < count; ++position)
            if (entries[position].flags & NodeFlag::folder)
                folders.push_back(first + position);
    }
    if (!in.atEnd())
        return damaged();
    return tree;
}

bool looksLikeSnapshot(const QString& path, QString* error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    QDataStream in(&file);
    in.setVersion(QDataStream::Qt_6_0);
    return readHeader(in, error);
}
