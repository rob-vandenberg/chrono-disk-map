#include "core/filter_run.h"

#include <QElapsedTimer>

// --- Version ------------------------------------------------------------
// filter_run.cpp 0.2.17

// --- Version history ----------------------------------------------------
// v0.2.17: A file changed or removed on the disk is counted again on its own, without filtering from the start
// v0.1.13: Initial release

void FilterRun::start(const FileTree& tree, const Filter& filter, qint64 now)
{
    m_tree = &tree;
    m_filter = filter;
    m_now = now;
    m_initialCount = static_cast<NodeIndex>(tree.nodeCount());
    m_cursor = 0;
    // Until reached, an element shows its full size; elements added later show nothing until filtered
    m_sizes.resize(m_initialCount);
    m_lengths.resize(m_initialCount);
    m_counts.resize(m_initialCount);
    for (NodeIndex node = 0; node < m_initialCount; ++node) {
        m_sizes[node] = tree.node(node).diskSize;
        m_lengths[node] = tree.node(node).size;
        m_counts[node] = tree.node(node).itemCount;
    }
    m_folders.assign(m_initialCount, FolderInfo{});
    m_fileShown.assign(m_initialCount, false);
    ++m_revision;
}

void FilterRun::stop()
{
    m_tree = nullptr;
    m_sizes.clear();
    m_sizes.shrink_to_fit();
    m_lengths.clear();
    m_lengths.shrink_to_fit();
    m_counts.clear();
    m_counts.shrink_to_fit();
    m_folders.clear();
    m_folders.shrink_to_fit();
    m_fileShown.clear();
    m_fileShown.shrink_to_fit();
    m_cursor = m_initialCount = 0;
    ++m_revision;
}

double FilterRun::progress() const
{
    if (!m_tree || m_initialCount == 0)
        return 1.0;
    return std::min(1.0, static_cast<double>(m_cursor) / m_initialCount);
}

void FilterRun::work(int budgetMs)
{
    if (!hasWork())
        return;
    QElapsedTimer clock;
    clock.start();
    const NodeIndex end = static_cast<NodeIndex>(m_tree->nodeCount());
    if (m_sizes.size() < end) {
        m_sizes.resize(end, 0);
        m_lengths.resize(end, 0);
        m_counts.resize(end, 0);
        m_folders.resize(end);
        m_fileShown.resize(end, false);
    }
    while (m_cursor < end) {
        filterNode(m_cursor++);
        if ((m_cursor & 0xff) == 0 && clock.elapsed() >= budgetMs)
            break;
    }
    ++m_revision;
}

void FilterRun::updateFile(NodeIndex file)
{
    // A file not reached yet is filtered when its turn comes; an element the first pass has not reached still shows
    // its full size, so it follows the tree's change
    if (!m_tree || file >= m_sizes.size() || m_tree->node(file).isFolder())
        return;
    const Node& node = m_tree->node(file);
    const bool removed = node.flags & NodeFlag::removed;
    if (isPending(file)) {
        // What it adds to its folders is its full size; a removed file no longer counts at all
        addToShown(file, (removed ? 0 : node.diskSize) - m_sizes[file], (removed ? 0 : node.size) - m_lengths[file]);
        if (removed)
            addToCount(node.parent, -1);
        ++m_revision;
        return;
    }
    if (file >= m_cursor)
        return;  // added after the first pass and not filtered yet: nothing of it counts
    // Filtered: it counts what it matches now
    bool shown = false;
    if (!removed) {
        FilterContext context;
        if (node.parent != noNode) {
            const FolderInfo& above = folderInfo(node.parent);
            context.folderMatches = above.folderBits;
            context.tags = above.tags;
        }
        if (node.tag())
            context.tags |= 1 << node.tag();
        shown = m_filter.matches(*m_tree, file, context, m_now);
    }
    addToShown(file, (shown ? node.diskSize : 0) - m_sizes[file], (shown ? node.size : 0) - m_lengths[file]);
    if (shown != m_fileShown[file])
        addToCount(node.parent, shown ? 1 : -1);
    m_fileShown[file] = shown;
    ++m_revision;
}

qint64 FilterRun::shownSize(NodeIndex node) const
{
    if (!m_tree)
        return 0;
    return node < m_sizes.size() ? m_sizes[node] : 0;
}

qint64 FilterRun::shownLength(NodeIndex node) const
{
    return m_tree && node < m_lengths.size() ? m_lengths[node] : 0;
}

qint64 FilterRun::shownItemCount(NodeIndex node) const
{
    return m_tree && node < m_counts.size() ? m_counts[node] : 0;
}

QString FilterRun::folderName(NodeIndex folder) const
{
    // The top of the scan holds its whole path: its own name is the last part of it
    const QString name = m_tree->name(folder);
    if (folder != m_tree->root())
        return name;
    const QString trimmed = name.endsWith('/') && name.size() > 1 ? name.chopped(1) : name;
    return trimmed.mid(trimmed.lastIndexOf('/') + 1);
}

const FilterRun::FolderInfo& FilterRun::folderInfo(NodeIndex folder)
{
    FolderInfo& info = m_folders[folder];
    if (!info.known) {
        const Node& node = m_tree->node(folder);
        FolderInfo above;
        if (node.parent != noNode)
            above = folderInfo(node.parent);
        info.folderBits = above.folderBits | m_filter.folderBits(folderName(folder));
        info.tags = above.tags | (node.tag() ? 1 << node.tag() : 0);
        info.known = true;
    }
    return info;
}

bool FilterRun::isMatchingFolder(NodeIndex folder) const
{
    return m_tree && (m_filter.folderBits(folderName(folder)) & m_filter.showingFolderBits());
}

void FilterRun::addToShown(NodeIndex from, qint64 diskSizeChange, qint64 lengthChange)
{
    for (NodeIndex node = from; node != noNode; node = m_tree->node(node).parent) {
        m_sizes[node] += diskSizeChange;
        m_lengths[node] += lengthChange;
    }
}

void FilterRun::addToCount(NodeIndex from, qint64 change)
{
    for (NodeIndex node = from; node != noNode; node = m_tree->node(node).parent)
        m_counts[node] += change;
}

void FilterRun::filterNode(NodeIndex index)
{
    const Node& node = m_tree->node(index);
    const bool initial = index < m_initialCount;
    if (node.flags & NodeFlag::removed) {
        m_sizes[index] = m_lengths[index] = m_counts[index] = 0;  // no longer in the tree
        return;
    }
    if (node.isFolder()) {
        folderInfo(index);
        if (initial) {
            // A folder shows only what matches below it: its own entry goes
            qint64 below = 0;
            qint64 lengthBelow = 0;
            for (NodeIndex child = node.firstChild; child != noNode; child = m_tree->node(child).nextSibling) {
                below += m_tree->node(child).diskSize;
                lengthBelow += m_tree->node(child).size;
            }
            addToShown(index, -(node.diskSize - below), -(node.size - lengthBelow));
            // The items a folder holds are the files that match: the folder itself no longer counts
            addToCount(node.parent, -1);
        }
        return;
    }
    FilterContext context;
    if (node.parent != noNode) {
        const FolderInfo& above = folderInfo(node.parent);
        context.folderMatches = above.folderBits;
        context.tags = above.tags;
    }
    if (node.tag())
        context.tags |= 1 << node.tag();
    const bool shown = m_filter.matches(*m_tree, index, context, m_now);
    m_fileShown[index] = shown;
    if (initial && !shown) {
        addToShown(index, -node.diskSize, -node.size);
        addToCount(node.parent, -1);
    } else if (!initial && shown) {
        addToShown(index, node.diskSize, node.size);
        addToCount(node.parent, 1);
    }
}
