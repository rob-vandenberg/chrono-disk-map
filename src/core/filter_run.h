#pragma once

#include "core/file_tree.h"
#include "core/filter.h"

#include <vector>

// --- Version ------------------------------------------------------------
// filter_run.h 0.2.18

// --- Version history ----------------------------------------------------
// v0.2.18: Whether a file is shown, for the export
// v0.2.17: A file changed or removed on the disk is counted again on its own, without filtering from the start
// v0.1.13: Initial release

// A filter applied to the tree of a master scan (SPECIFICATION.md 8.2, 8.3): the size every element shows under it.
// It works in small portions on the thread of the user interface, so the program never freezes: the elements it has
// not reached yet keep their full size (they are drawn faded), and the elements a running scan adds later are
// filtered as they arrive.
class FilterRun
{
public:
    // Starts filtering the tree from the beginning; now is the time to measure ages against (seconds since 1970)
    void start(const FileTree& tree, const Filter& filter, qint64 now);
    // No filter: every element shows its full size
    void stop();
    bool isActive() const { return m_tree != nullptr; }
    // The first pass over the tree is not done yet
    bool isFiltering() const { return m_tree && m_cursor < m_initialCount; }
    // How far the first pass is, 0 to 1
    double progress() const;
    // There is work: the first pass, or elements a scan added
    bool hasWork() const { return m_tree && m_cursor < m_tree->nodeCount(); }
    // Filters for about budgetMs milliseconds
    void work(int budgetMs);
    // A file changed on the disk, or was taken out of the tree: what it shows is counted again (4.6)
    void updateFile(NodeIndex file);

    // The size on disk an element shows under the filter
    qint64 shownSize(NodeIndex node) const;
    // A folder under the filter: the length in bytes and the number of files of what matches below it
    qint64 shownLength(NodeIndex node) const;
    qint64 shownItemCount(NodeIndex node) const;
    // The element has not been filtered yet and shows its full size
    bool isPending(NodeIndex node) const { return m_tree && node >= m_cursor && node < m_initialCount; }
    // A file is shown: it matched, or it has not been filtered yet and shows its full size
    bool isShownFile(NodeIndex file) const
    {
        return isPending(file) || (file < m_cursor && file < m_fileShown.size() && m_fileShown[file]);
    }
    // The folder's own name meets a folder condition that shows its files (its header is bold, 8.6.7)
    bool isMatchingFolder(NodeIndex folder) const;
    const std::vector<qint64>* shownSizes() const { return m_tree ? &m_sizes : nullptr; }
    const Filter& filter() const { return m_filter; }
    // Changes whenever a shown size changes
    quint64 revision() const { return m_revision; }

private:
    struct FolderInfo
    {
        quint32 folderBits = 0;     // the folder conditions met by this folder or one above it
        quint8 tags = 0;            // the tags of this folder and of the folders above it, one bit each
        bool known = false;
    };
    const FolderInfo& folderInfo(NodeIndex folder);
    QString folderName(NodeIndex folder) const;
    void filterNode(NodeIndex node);
    void addToShown(NodeIndex from, qint64 diskSizeChange, qint64 lengthChange);
    void addToCount(NodeIndex from, qint64 change);

    const FileTree* m_tree = nullptr;
    Filter m_filter;
    qint64 m_now = 0;
    std::vector<qint64> m_sizes;
    std::vector<qint64> m_lengths;
    std::vector<qint64> m_counts;
    std::vector<FolderInfo> m_folders;
    std::vector<bool> m_fileShown;  // a filtered file matched (it counts in its folders)
    NodeIndex m_cursor = 0;
    NodeIndex m_initialCount = 0;
    quint64 m_revision = 0;
};
