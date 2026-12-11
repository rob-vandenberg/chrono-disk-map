#pragma once

#include "core/file_tree.h"

#include <QByteArray>
#include <QHash>
#include <QObject>

// --- Version ------------------------------------------------------------
// change_watcher.h 0.2.17

// --- Version history ----------------------------------------------------
// v0.2.17: Initial release

class QSocketNotifier;

// Watches folders of a scan with the kernel's inotify (SPECIFICATION.md 4.6) and says which folder had an entry
// created, changed, moved or removed. Reads its events on the thread that made it.
class ChangeWatcher : public QObject
{
    Q_OBJECT

public:
    explicit ChangeWatcher(QObject* parent = nullptr);
    ~ChangeWatcher() override;

    bool isWorking() const { return m_descriptor >= 0; }
    // Watches one folder. Returns false when the system's limit on watches is reached (limitReached() then says so);
    // a folder that vanished or cannot be read is simply not watched and returns true.
    bool watch(NodeIndex folder, const QByteArray& path);
    void forget(NodeIndex folder);
    void forgetAll();
    bool isWatched(NodeIndex folder) const { return m_byFolder.contains(folder); }
    qsizetype watchCount() const { return m_byFolder.size(); }
    bool limitReached() const { return m_limitReached; }
    // A limit of the program's own below the system's (0: only the system's), so the limit can be met on purpose
    void setMaximumWatches(qsizetype maximum) { m_maximum = maximum; }

signals:
    // An entry of this folder was created, changed, moved or removed
    void folderChanged(NodeIndex folder);
    // The kernel dropped events: what changed is no longer known
    void eventsLost();

private:
    void readEvents();

    int m_descriptor = -1;
    QSocketNotifier* m_notifier = nullptr;
    QHash<int, NodeIndex> m_byWatch;
    QHash<NodeIndex, int> m_byFolder;
    bool m_limitReached = false;
    qsizetype m_maximum = 0;
};
