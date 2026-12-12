#include "core/scanner.h"
#include <QCoreApplication>

#include "core/folder_reader.h"
#include "core/partition_space.h"
#include "core/snapshot.h"

#include <QElapsedTimer>
#include <QHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <sys/stat.h>
#include <QThread>
#include <algorithm>

// --- Version ------------------------------------------------------------
// scanner.cpp 1.0.29

// --- Version history ----------------------------------------------------
// v1.0.29: The messages a person sees go through the translation call
// v0.3.23: The log names the entry that refused; refusals that are normal on Linux are not logged
// v0.2.19: A snapshot instead of a scan
// v0.2.17: File system changes detection: watching the scanned folders, bringing changed folders up to date
// v0.1.16: Renaming an element on the disk and in the tree
// v0.1.15: Finding a folder by its path; telling the views when the tree is replaced or read again
// v0.1.14: Taking an element out after it went to the Trash; the colour tags
// v0.0.12: The expected total of a partition's scan, for its progress
// v0.0.4: Initial release

namespace {
constexpr int takeIntervalMilliseconds = 10;
constexpr int takeBudgetMilliseconds = 4;  // the longest the user interface is kept busy at a time
constexpr int watchBudgetMilliseconds = 8;
constexpr int changeSettleMilliseconds = 300;  // a burst of changes (a file being written) is read once

QString systemWatchLimit()
{
    QFile file(QStringLiteral("/proc/sys/fs/inotify/max_user_watches"));
    if (!file.open(QIODevice::ReadOnly))
        return QString();
    return QString::fromLatin1(file.readAll().trimmed());
}
}

Scanner::Scanner(MountTable mounts, QObject* parent)
    : QObject(parent), m_mounts(std::move(mounts))
{
    m_takeTimer.setInterval(takeIntervalMilliseconds);
    connect(&m_takeTimer, &QTimer::timeout, this, &Scanner::takeListings);
    m_watchTimer.setInterval(takeIntervalMilliseconds);
    connect(&m_watchTimer, &QTimer::timeout, this, &Scanner::watchSome);
    m_changeTimer.setSingleShot(true);
    connect(&m_changeTimer, &QTimer::timeout, this, &Scanner::applyChanges);
    connect(&m_watcher, &ChangeWatcher::folderChanged, this, &Scanner::folderChanged);
    connect(&m_watcher, &ChangeWatcher::eventsLost, this, [this] {
        emit notice(QStringLiteral("Too many changes at once: some were missed. \"Perform a new master scan\" shows "
                                   "them."));
    });
}

Scanner::~Scanner()
{
    stopWorkers();
}

bool Scanner::start(const QByteArray& path, QString* error)
{
    EntryData root;
    quint64 device = 0;
    QString reason;
    if (!readStartPlace(path, root, device, reason)) {
        if (error)
            *error = reason;
        return false;
    }
    if (const Mount* mount = m_mounts.mountAt(path); mount && isRealDiskPartition(*mount))
        root.flags |= NodeFlag::mountPoint;
    stop();  // only now: a place that cannot be scanned leaves a running scan alone
    const bool replacing = m_tree != nullptr;
    if (replacing)
        emit aboutToReplaceTree();
    m_startPlace = path;
    m_expectedSize = (root.flags & NodeFlag::mountPoint) ? expectedSizeOf(path) : 0;
    m_tree = std::make_unique<FileTree>(root);
    m_warnings.clear();
    m_hardLinks.clear();
    m_generations.clear();
    m_enteredDevices = {{device, m_tree->root()}};
    m_watcher.forgetAll();
    m_watchTimer.stop();
    m_watchWalk.clear();
    m_changeTimer.stop();
    m_changedFolders.clear();
    m_changesOnly = false;
    m_snapshot = false;
    startWorkers();
    enqueue(m_tree->root(), path);
    if (replacing)
        emit treeReplaced();
    return true;
}

bool Scanner::loadSnapshot(const QString& file, QString* error)
{
    std::unique_ptr<FileTree> tree = readSnapshot(file, error);
    if (!tree)
        return false;
    stop();
    const bool replacing = m_tree != nullptr;
    if (replacing)
        emit aboutToReplaceTree();
    m_watcher.forgetAll();
    m_watchTimer.stop();
    m_watchWalk.clear();
    m_changeTimer.stop();
    m_changedFolders.clear();
    m_detectChanges = false;
    m_snapshot = true;
    m_changesOnly = false;
    m_tree = std::move(tree);
    m_startPlace = m_tree->nameBytes(m_tree->root());
    m_expectedSize = 0;
    m_warnings.clear();
    m_hardLinks.clear();
    m_generations.clear();
    m_enteredDevices.clear();
    if (replacing)
        emit treeReplaced();
    return true;
}

NodeIndex Scanner::findFolder(const QByteArray& path) const
{
    if (!m_tree)
        return noNode;
    if (path == m_startPlace)
        return m_tree->root();
    const QByteArray prefix = m_startPlace.endsWith('/') ? m_startPlace : m_startPlace + '/';
    if (!path.startsWith(prefix))
        return noNode;
    // Walk down the tree, one name at a time; a folder not yet read is not found
    NodeIndex node = m_tree->root();
    for (const QByteArray& name : path.mid(prefix.size()).split('/')) {
        if (name.isEmpty())
            continue;
        NodeIndex found = noNode;
        for (NodeIndex child = m_tree->node(node).firstChild; child != noNode;
             child = m_tree->node(child).nextSibling) {
            if (m_tree->node(child).isFolder() && m_tree->nameBytes(child) == name) {
                found = child;
                break;
            }
        }
        if (found == noNode)
            return noNode;
        node = found;
    }
    return node;
}

qint64 Scanner::expectedSizeOf(const QByteArray& path) const
{
    // The start partition and every real partition mounted below it, each once, as the scan enters them (4.5)
    const QByteArray prefix = path.endsWith('/') ? path : path + '/';
    QSet<QByteArray> sources;
    qint64 total = 0;
    for (const Mount& mount : m_mounts.mounts()) {
        const bool inside = mount.mountPoint == path || mount.mountPoint.startsWith(prefix);
        if (!inside || !isRealDiskPartition(mount) || m_mounts.mountAt(mount.mountPoint) != &mount
            || sources.contains(mount.source))
            continue;
        sources.insert(mount.source);
        const PartitionSpace space = partitionSpace(mount.mountPoint);
        if (space.known)
            total += space.used;
    }
    return total;
}

double Scanner::progress() const
{
    if (m_expectedSize <= 0 || !m_tree || (isRunning() && m_changesOnly))
        return -1;  // a plain folder, or the reading of changes: no total to measure against
    const double share = static_cast<double>(m_tree->node(m_tree->root()).diskSize) / m_expectedSize;
    // The used space also holds what no scan reaches (unreadable folders, the file system's own blocks), so the scan
    // shows at most 99 % while it runs and is done when it ends
    return isRunning() ? std::min(share, 0.99) : 1.0;
}

void Scanner::rescan(NodeIndex folder)
{
    // A folder the scan never enters (a virtual or network file system, a partition counted elsewhere) stays empty;
    // a snapshot is never read again from the disk
    if (m_snapshot || !m_tree || !m_tree->node(folder).isFolder() || m_tree->node(folder).flags & NodeFlag::notEntered)
        return;
    if (m_workers.empty())
        startWorkers();
    m_changesOnly = false;
    m_generations[folder] = m_generations.value(folder, 0) + 1;
    markRemoved(folder);
    m_tree->removeChildren(folder);
    m_tree->setFlags(folder, NodeFlag::scanned | NodeFlag::unreadable, false);
    enqueue(folder, m_tree->pathBytes(folder));
    emit rescanStarted(folder);
}

void Scanner::removeElement(NodeIndex index)
{
    if (!m_tree || index == m_tree->root() || m_tree->node(index).flags & NodeFlag::removed)
        return;
    takeOut(index);
}

void Scanner::takeOut(NodeIndex index)
{
    markRemoved(index);
    m_tree->setFlags(index, NodeFlag::removed, true);
    m_tree->removeNode(index);
    emit elementRemoved(index);
}

void Scanner::setTag(NodeIndex index, int tag)
{
    if (!m_tree)
        return;
    m_tree->setTag(index, tag);
    emit tagsChanged();
}

bool Scanner::renameElement(NodeIndex index, const QString& newName, QString* error)
{
    auto refuse = [error](const QString& reason) {
        if (error)
            *error = reason;
        return false;
    };
    if (!m_tree || index == m_tree->root() || m_tree->node(index).flags & NodeFlag::removed)
        return refuse(QCoreApplication::translate("Scanner", "This element cannot be renamed."));
    // Spaces at the ends of a name are allowed on Linux: the name is taken as typed
    const QString name = newName;
    if (name.trimmed().isEmpty() || name == QStringLiteral(".") || name == QStringLiteral(".."))
        return refuse(QCoreApplication::translate("Scanner", "Please give a name."));
    if (name.contains(QLatin1Char('/')))
        return refuse(QCoreApplication::translate("Scanner", "A name cannot hold \"/\"."));
    const QByteArray from = m_tree->pathBytes(index);
    const QByteArray folder = m_tree->pathBytes(m_tree->node(index).parent);
    const QString to = QFile::decodeName(folder) + (folder.endsWith('/') ? QString() : QStringLiteral("/")) + name;
    // On a disk that ignores capitals (a FAT stick) "A.txt" is the same file as "a.txt": that is no clash
    struct stat fromStatus {};
    struct stat toStatus {};
    const bool sameFile = ::lstat(from.constData(), &fromStatus) == 0
                          && ::lstat(QFile::encodeName(to).constData(), &toStatus) == 0
                          && fromStatus.st_dev == toStatus.st_dev && fromStatus.st_ino == toStatus.st_ino;
    if ((QFileInfo::exists(to) || QFileInfo(to).isSymLink()) && !sameFile)
        return refuse(QCoreApplication::translate("Scanner", "\"%1\" already exists.").arg(name));
    if (!QDir().rename(QFile::decodeName(from), to))
        return refuse(QCoreApplication::translate("Scanner", "\"%1\" could not be renamed.").arg(QFile::decodeName(from)));
    m_tree->setName(index, QFile::encodeName(name));
    emit elementRenamed(index);
    // A running scan may still read below a renamed folder by its old path: it reads it again by the new one
    if (isRunning() && m_tree->node(index).isFolder())
        rescan(index);
    return true;
}

void Scanner::removeTagsBelow(NodeIndex folder)
{
    if (!m_tree)
        return;
    std::vector<NodeIndex> pending{folder};
    while (!pending.empty()) {
        const NodeIndex index = pending.back();
        pending.pop_back();
        if (m_tree->node(index).tag())
            m_tree->setTag(index, 0);
        for (NodeIndex child = m_tree->node(index).firstChild; child != noNode;
             child = m_tree->node(child).nextSibling)
            pending.push_back(child);
    }
    emit tagsChanged();
}

void Scanner::markRemoved(NodeIndex folder)
{
    std::vector<NodeIndex> pending = m_tree->children(folder);
    while (!pending.empty()) {
        const NodeIndex index = pending.back();
        pending.pop_back();
        m_tree->setFlags(index, NodeFlag::removed, true);
        const std::vector<NodeIndex> below = m_tree->children(index);
        pending.insert(pending.end(), below.begin(), below.end());
    }
}

void Scanner::stop()
{
    const bool wasRunning = isRunning();
    stopWorkers();
    m_takeTimer.stop();
    m_outstanding = 0;
    if (wasRunning)
        emit finished();
}

void Scanner::startWorkers()
{
    {
        std::lock_guard guard(m_lock);
        m_stopping = false;
    }
    const int count = std::clamp(QThread::idealThreadCount(), 2, 8);
    for (int number = 0; number < count; ++number)
        m_workers.emplace_back([this] { workerLoop(); });
    m_takeTimer.start();
}

void Scanner::stopWorkers()
{
    {
        std::lock_guard guard(m_lock);
        m_stopping = true;
        m_jobs.clear();
        m_listings.clear();
    }
    m_wake.notify_all();
    for (std::thread& worker : m_workers)
        worker.join();
    m_workers.clear();
}

void Scanner::enqueue(NodeIndex folder, const QByteArray& path, bool refresh)
{
    ++m_outstanding;
    {
        std::lock_guard guard(m_lock);
        m_jobs.push_back({folder, path, m_generations.value(folder, 0), refresh});
    }
    m_wake.notify_one();
}

void Scanner::workerLoop()
{
    for (;;) {
        Job job;
        {
            std::unique_lock guard(m_lock);
            m_wake.wait(guard, [this] { return m_stopping || !m_jobs.empty(); });
            if (m_stopping)
                return;
            // The newest folder first: the scan goes deep before wide and keeps few folders waiting
            job = std::move(m_jobs.back());
            m_jobs.pop_back();
        }
        FolderListing listing = readFolder(job.folder, job.path, m_mounts, job.folder == 0);
        listing.generation = job.generation;
        listing.refresh = job.refresh;
        std::lock_guard guard(m_lock);
        if (m_stopping)
            return;
        m_listings.push_back(std::move(listing));
    }
}

void Scanner::takeListings()
{
    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < takeBudgetMilliseconds) {
        std::vector<FolderListing> taken;
        {
            std::lock_guard guard(m_lock);
            if (m_listings.empty())
                break;
            const std::size_t count = std::min<std::size_t>(m_listings.size(), 64);
            std::move(m_listings.end() - static_cast<std::ptrdiff_t>(count), m_listings.end(),
                      std::back_inserter(taken));
            m_listings.resize(m_listings.size() - count);
        }
        for (FolderListing& listing : taken)
            insertListing(listing);
    }
    if (m_outstanding == 0 && m_takeTimer.isActive()) {
        m_takeTimer.stop();
        stopWorkers();
        emit finished();
        if (m_detectChanges && m_changesOnly) {
            // Only the folders the changes brought are new: they are watched, the rest already is
            for (auto& folder : m_newFolders)
                m_watchWalk.push_back(std::move(folder));
            m_newFolders.clear();
            if (!m_watchWalk.empty() && m_watcher.isWorking() && !m_watcher.limitReached())
                m_watchTimer.start();
        } else if (m_detectChanges) {
            startWatching();
        }
    }
}

void Scanner::insertListing(FolderListing& listing)
{
    --m_outstanding;
    if (!m_tree || m_tree->node(listing.folder).flags & NodeFlag::removed)
        return;
    if (listing.generation != m_generations.value(listing.folder, 0))  // the folder is being read again
        return;
    if (listing.refresh) {
        applyListing(listing);
        return;
    }
    const NodeIndex folder = listing.folder;
    m_tree->setFlags(folder, NodeFlag::scanned, true);
    if (listing.unreadable) {
        m_tree->setFlags(folder, NodeFlag::unreadable, true);
        // A refusal of a folder of root or another user is normal on Linux: its space shows as unknown space, but it
        // is no news for the log
        if (!listing.refusalExpected) {
            const QString text = QStringLiteral("Cannot read folder \"%1\": %2")
                                     .arg(QFile::decodeName(listing.path), listing.error);
            m_warnings << text;
            emit warning(text);
        }
    }
    const QByteArray prefix = listing.path.endsWith('/') ? listing.path : listing.path + '/';
    for (const FolderListing::EntryProblem& problem : listing.entryProblems) {
        if (problem.expected)
            continue;
        const QString text = QStringLiteral("Cannot read \"%1\": %2").arg(QFile::decodeName(prefix + problem.name), problem.error);
        m_warnings << text;
        emit warning(text);
    }
    appendListing(listing);
}

void Scanner::appendListing(FolderListing& listing)
{
    const NodeIndex folder = listing.folder;
    // Hard links: the first path found counts the file; every other path to it counts nothing
    std::vector<bool> enter(listing.entries.size(), false);
    const NodeIndex first = static_cast<NodeIndex>(m_tree->nodeCount());  // where appendChildren puts them
    for (std::size_t position = 0; position < listing.entries.size(); ++position) {
        EntryData& entry = listing.entries[position];
        if (const quint64 inode = listing.hardLinkKeys[position]) {
            const QPair<quint64, quint64> key(listing.devices[position], inode);
            const auto owner = m_hardLinks.constFind(key);
            // An owner at or past `first` is an entry of this same folder, not yet in the tree
            const bool counted = owner != m_hardLinks.cend()
                                 && (*owner >= first || !(m_tree->node(*owner).flags & NodeFlag::removed));
            if (counted) {
                entry.size = 0;
                entry.diskSize = 0;
            } else {
                m_hardLinks.insert(key, first + static_cast<NodeIndex>(position));
            }
        }
        if (!(entry.flags & NodeFlag::folder))
            continue;
        if (listing.isMountPoint[position]) {
            const QByteArray path = (listing.path.endsWith('/') ? listing.path : listing.path + '/') + entry.name;
            const Mount* mount = m_mounts.mountAt(path);
            const bool real = mount && isRealDiskPartition(*mount);
            // A partition counts as entered while the folder that entered it is still in the tree
            const auto entered = m_enteredDevices.constFind(listing.devices[position]);
            const bool counted = entered != m_enteredDevices.cend()
                                 && !(m_tree->node(*entered).flags & NodeFlag::removed);
            if (real && !counted) {
                m_enteredDevices.insert(listing.devices[position], first + static_cast<NodeIndex>(position));
                entry.flags |= NodeFlag::mountPoint;
                enter[position] = true;
            } else {
                // A virtual or network file system, or a partition already counted elsewhere: an empty folder
                entry.flags |= NodeFlag::notEntered;
                entry.size = 0;
                entry.diskSize = 0;
            }
        } else {
            enter[position] = true;
        }
    }
    m_tree->appendChildren(folder, listing.entries);
    const QByteArray prefix = listing.path.endsWith('/') ? listing.path : listing.path + '/';
    for (std::size_t position = 0; position < listing.entries.size(); ++position) {
        if (enter[position])
            enqueue(first + static_cast<NodeIndex>(position), prefix + listing.entries[position].name);
    }
}

void Scanner::setChangesDetection(bool on)
{
    if (m_snapshot)
        return;  // a snapshot has no disk to watch
    if (on == m_detectChanges)
        return;
    m_detectChanges = on;
    if (!on) {
        m_watcher.forgetAll();
        m_watchTimer.stop();
        m_watchWalk.clear();
        m_changeTimer.stop();
        m_changedFolders.clear();
    } else if (m_tree && !isRunning()) {
        startWatching();
    }
}

void Scanner::startWatching()
{
    // Every folder read is visited again, a little at a time; the ones already watched are passed by
    if (!m_tree || !m_watcher.isWorking() || m_watcher.limitReached())
        return;
    m_watchWalk.clear();
    m_newFolders.clear();
    m_watchWalk.emplace_back(m_tree->root(), m_startPlace);
    m_watchTimer.start();
}

void Scanner::watchSome()
{
    QElapsedTimer clock;
    clock.start();
    while (!m_watchWalk.empty() && clock.elapsed() < watchBudgetMilliseconds) {
        auto [folder, path] = std::move(m_watchWalk.back());
        m_watchWalk.pop_back();
        const Node& node = m_tree->node(folder);
        constexpr quint16 skipped = NodeFlag::removed | NodeFlag::notEntered | NodeFlag::unreadable;
        if (!(node.flags & NodeFlag::scanned) || node.flags & skipped)
            continue;
        if (!m_watcher.watch(folder, path)) {
            m_watchWalk.clear();
            const QString limit = systemWatchLimit();
            emit notice(QStringLiteral("The system's limit of %1 watched folders is reached: changes in \"%2\" and the "
                                       "folders not yet watched are not detected.")
                            .arg(limit.isEmpty() ? QStringLiteral("?") : limit, QFile::decodeName(path)));
            break;
        }
        const QByteArray prefix = path.endsWith('/') ? path : path + '/';
        for (NodeIndex child = node.firstChild; child != noNode; child = m_tree->node(child).nextSibling)
            if (m_tree->node(child).isFolder())
                m_watchWalk.emplace_back(child, prefix + m_tree->nameBytes(child));
    }
    if (m_watchWalk.empty())
        m_watchTimer.stop();
}

void Scanner::folderChanged(NodeIndex folder)
{
    if (!m_tree || folder >= m_tree->nodeCount())
        return;
    if (m_tree->node(folder).flags & NodeFlag::removed) {
        m_watcher.forget(folder);  // a folder moved away keeps its watch: it is no longer ours
        return;
    }
    m_changedFolders.insert(folder);
    if (!m_changeTimer.isActive())
        m_changeTimer.start(changeSettleMilliseconds);
}

void Scanner::applyChanges()
{
    // The workers read the changed folders again, so a big folder never keeps the window waiting
    constexpr quint16 skipped = NodeFlag::removed | NodeFlag::notEntered;
    for (const NodeIndex folder : std::as_const(m_changedFolders)) {
        const quint16 flags = m_tree->node(folder).flags;
        if (flags & skipped || !(flags & NodeFlag::scanned))
            continue;  // taken out, or still waiting to be read
        if (!isRunning()) {
            m_changesOnly = true;
            if (m_workers.empty())
                startWorkers();
            emit changesStarted();
        }
        enqueue(folder, m_tree->pathBytes(folder), true);
    }
    m_changedFolders.clear();
}

void Scanner::applyListing(FolderListing& listing)
{
    const NodeIndex folder = listing.folder;
    constexpr quint16 skipped = NodeFlag::removed | NodeFlag::notEntered;
    if (m_tree->node(folder).flags & skipped || listing.unreadable)
        return;  // gone: the folder above it reports that
    const QByteArray& path = listing.path;
    QList<NodeIndex> changed;
    QHash<QByteArray, NodeIndex> existing;
    for (NodeIndex child = m_tree->node(folder).firstChild; child != noNode; child = m_tree->node(child).nextSibling)
        existing.insert(m_tree->nameBytes(child), child);
    FolderListing added;
    added.folder = folder;
    added.path = path;
    for (std::size_t position = 0; position < listing.entries.size(); ++position) {
        EntryData& entry = listing.entries[position];
        const auto found = existing.constFind(entry.name);
        const NodeIndex child = found == existing.cend() ? noNode : *found;
        if (child != noNode) {
            existing.erase(found);
            const Node& node = m_tree->node(child);
            const bool isFolder = entry.flags & NodeFlag::folder;
            if (node.isFolder() == isFolder) {
                if (isFolder)
                    continue;  // a folder's own changes come from its own watch
                if (const quint64 inode = listing.hardLinkKeys[position]) {
                    // A file with several links counts at one path only
                    const QPair<quint64, quint64> key(listing.devices[position], inode);
                    const NodeIndex owner = m_hardLinks.value(key, noNode);
                    if (owner != noNode && owner != child && !(m_tree->node(owner).flags & NodeFlag::removed)) {
                        entry.size = 0;
                        entry.diskSize = 0;
                    } else {
                        m_hardLinks.insert(key, child);
                    }
                }
                if (entry.size != node.size || entry.diskSize != node.diskSize || entry.modifyTime != node.modifyTime) {
                    m_tree->updateEntry(child, entry);
                    changed << child;
                }
                continue;
            }
            takeOut(child);  // a file became a folder, or the other way round: the new one comes in below
        }
        added.entries.push_back(std::move(entry));
        added.devices.push_back(listing.devices[position]);
        added.hardLinkKeys.push_back(listing.hardLinkKeys[position]);
        added.isMountPoint.push_back(listing.isMountPoint[position]);
    }
    // What is no longer there vanished
    for (auto gone = existing.cbegin(); gone != existing.cend(); ++gone) {
        const QString vanished = m_tree->path(gone.value());
        m_watcher.forget(gone.value());
        takeOut(gone.value());
        emit notice(QStringLiteral("\"%1\" vanished.").arg(vanished));
    }
    if (!added.entries.empty()) {
        const NodeIndex first = static_cast<NodeIndex>(m_tree->nodeCount());
        const std::size_t count = added.entries.size();
        appendListing(added);  // new folders are read by the workers too
        const QByteArray prefix = path.endsWith('/') ? path : path + '/';
        for (std::size_t position = 0; position < count; ++position) {
            const NodeIndex index = first + static_cast<NodeIndex>(position);
            changed << index;
            if (m_tree->node(index).isFolder() && !(m_tree->node(index).flags & NodeFlag::notEntered))
                m_newFolders.emplace_back(index, prefix + m_tree->nameBytes(index));
        }
    }
    if (!changed.isEmpty())
        emit changesApplied(changed);
}
