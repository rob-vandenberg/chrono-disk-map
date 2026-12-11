#pragma once

#include "core/file_tree.h"
#include "core/mount_table.h"

#include <QHash>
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
// scanner.h 0.1.16

// --- Version history ----------------------------------------------------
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

    bool isRunning() const { return m_outstanding > 0; }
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

private:
    struct Job
    {
        NodeIndex folder;
        QByteArray path;
        quint32 generation;
    };

    void startWorkers();
    void stopWorkers();
    void workerLoop();
    void enqueue(NodeIndex folder, const QByteArray& path);
    void takeListings();
    void insertListing(FolderListing& listing);
    void markRemoved(NodeIndex folder);
    qint64 expectedSizeOf(const QByteArray& path) const;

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
};
