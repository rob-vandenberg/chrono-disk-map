#pragma once

#include "core/file_tree.h"
#include "core/change_watcher.h"
#include "core/mount_table.h"

#include <QHash>
#include <QSet>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

// --- Version ------------------------------------------------------------
// scanner.h 0.2.19

// --- Version history ----------------------------------------------------
// v0.2.19: A snapshot instead of a scan
// v0.2.17: File system changes detection: watching the scanned folders, bringing changed folders up to date
// v0.1.16: Renaming an element on the disk and in the tree
// v0.1.15: Finding a folder by its path; telling the views when the tree is replaced or read again
// v0.1.14: Taking an element out after it went to the Trash; the colour tags
// v0.0.12: The expected total of a partition's scan, for its progress
// v0.0.4: Initial release

struct FolderListing;

// One master scan (SPECIFICATION.md chapter 4): reads the start place and everything below it in worker threads and
// puts what they read into its FileTree on the thread that made the scanner, a little at a time, so that the user
// interface never waits. Hard links are counted once, symbolic links never followed, real disk partitions mounted
// below the start place entered, virtual and network file systems never entered.
class Scanner : public QObject
{
    Q_OBJECT

public:
    explicit Scanner(MountTable mounts, QObject* parent = nullptr);
    ~Scanner() override;

    // Starts a scan of a folder. Returns false, with the reason, when the place cannot be scanned.
    bool start(const QByteArray& path, QString* error = nullptr);
    // Opens a snapshot instead of scanning (13.2): it behaves like a finished scan, without change detection.
    // Returns false, with the reason, when the file is no snapshot or is damaged.
    bool loadSnapshot(const QString& file, QString* error = nullptr);
    bool isSnapshot() const { return m_snapshot; }
    // Reads one folder of the tree again, with everything below it.
    void rescan(NodeIndex folder);
    // Takes an element out of the tree, with everything below it, after it went to the Trash; a running scan
    // ignores what it still reads below it.
    void removeElement(NodeIndex index);
    // The colour tags belong to the master scan (SPECIFICATION.md 9.5): every view on it sees a change
    void setTag(NodeIndex index, int tag);
    // Renames an element on the disk and in the tree; false, with the reason, when the disk refused
    bool renameElement(NodeIndex index, const QString& newName, QString* error = nullptr);
    void removeTagsBelow(NodeIndex folder);
    // Stops every worker; what was read so far stays in the tree.
    void stop();

    // Watching the folders after the scan, and bringing the tree up to date when they change (4.6); on by default
    void setChangesDetection(bool on);
    bool changesDetection() const { return m_detectChanges; }
    bool isWatched(NodeIndex folder) const { return m_watcher.isWatched(folder); }
    // Fewer watches than the system allows (0: the system's limit)
    void setWatchLimit(qsizetype maximum) { m_watcher.setMaximumWatches(maximum); }

    // Reading folders: a scan, or the new folders a change brought
    bool isRunning() const { return m_outstanding > 0; }
    // A scan runs (not only the reading of changes)
    bool isScanning() const { return isRunning() && !m_changesOnly; }
    // The last reading that ended (finished()) was brought by changes, not by a scan
    bool readChangesOnly() const { return m_changesOnly; }
    FileTree* tree() const { return m_tree.get(); }
    QByteArray startPlace() const { return m_startPlace; }
    // The folder at a path below the start place; noNode when it is not in the tree (yet)
    NodeIndex findFolder(const QByteArray& path) const;
    const QStringList& warnings() const { return m_warnings; }
    // The space a scan of a partition's top folder will find: the used space of that partition and of every real
    // partition mounted below it; 0 for a plain folder, whose total is unknown until the scan ends
    qint64 expectedSize() const { return m_expectedSize; }
    // How far the scan is, 0 to 1, below 1 while it runs; -1 when its total is unknown
    double progress() const;

signals:
    void finished();
    // An element was taken out of the tree
    void elementRemoved(NodeIndex index);
    // A tag was set or removed
    void tagsChanged();
    // An element got a new name
    void elementRenamed(NodeIndex index);
    // A new start throws the tree away: before (the old tree can still be read) and after (the new one is there)
    void aboutToReplaceTree();
    void treeReplaced();
    // A folder is being read again: what was below it left the tree
    void rescanStarted(NodeIndex folder);
    // A folder that could not be read, with the reason (for the log console, SPECIFICATION.md 4.7)
    void warning(const QString& text);
    // Another line for the log console: a watched element that vanished, the limit on watches reached (15.1)
    void notice(const QString& text);
    // Changes on the disk reached the tree: these elements are new or changed (drawn briefly in the hover colour)
    void changesApplied(const QList<NodeIndex>& changed);
    // Reading changes started, while no scan ran
    void changesStarted();

private:
    struct Job
    {
        NodeIndex folder;
        QByteArray path;
        quint32 generation;
        bool refresh;
    };

    void startWorkers();
    void stopWorkers();
    void workerLoop();
    void enqueue(NodeIndex folder, const QByteArray& path, bool refresh = false);
    void takeListings();
    void insertListing(FolderListing& listing);
    void markRemoved(NodeIndex folder);
    qint64 expectedSizeOf(const QByteArray& path) const;
    void appendListing(FolderListing& listing);
    void takeOut(NodeIndex index);
    void startWatching();
    void watchSome();
    void folderChanged(NodeIndex folder);
    void applyChanges();
    void applyListing(FolderListing& listing);

    MountTable m_mounts;
    std::unique_ptr<FileTree> m_tree;
    QByteArray m_startPlace;
    qint64 m_expectedSize = 0;
    QStringList m_warnings;

    // Shared with the workers
    std::mutex m_lock;
    std::condition_variable m_wake;
    std::deque<Job> m_jobs;
    std::vector<FolderListing> m_listings;
    bool m_stopping = false;
    std::vector<std::thread> m_workers;

    // On the scanner's own thread only
    QTimer m_takeTimer;
    qint64 m_outstanding = 0;                       // folders enqueued whose listing is not yet in the tree
    QHash<QPair<quint64, quint64>, NodeIndex> m_hardLinks;  // (device, inode) to the node that counts it
    QHash<NodeIndex, quint32> m_generations;        // how often a folder was read again
    QHash<quint64, NodeIndex> m_enteredDevices;     // partitions entered, by the folder that entered them, so a
                                                    // second mount of one partition is not counted twice

    // File system changes detection
    ChangeWatcher m_watcher;
    bool m_detectChanges = true;
    bool m_snapshot = false;
    bool m_changesOnly = false;                     // what is being read was brought by changes, not by a scan
    QTimer m_watchTimer;                            // adds the watches a little at a time
    std::vector<std::pair<NodeIndex, QByteArray>> m_watchWalk;  // folders still to visit, with their paths
    QSet<NodeIndex> m_changedFolders;
    std::vector<std::pair<NodeIndex, QByteArray>> m_newFolders;  // folders changes brought, to watch once read
    QTimer m_changeTimer;                           // waits for a burst of changes to settle
};
