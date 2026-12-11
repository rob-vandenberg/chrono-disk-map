#include "core/change_watcher.h"

#include <QSocketNotifier>
#include <cerrno>
#include <sys/inotify.h>
#include <unistd.h>

// --- Version ------------------------------------------------------------
// change_watcher.cpp 0.2.17

// --- Version history ----------------------------------------------------
// v0.2.17: Initial release

namespace {
// What changes a folder's content; the folder's own removal or move is reported by the folder above it
constexpr uint32_t watchedEvents = IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO | IN_CLOSE_WRITE | IN_MODIFY
                                   | IN_ATTRIB | IN_ONLYDIR | IN_DONT_FOLLOW | IN_EXCL_UNLINK;
}

ChangeWatcher::ChangeWatcher(QObject* parent)
    : QObject(parent)
{
    m_descriptor = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (m_descriptor < 0)
        return;
    m_notifier = new QSocketNotifier(m_descriptor, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &ChangeWatcher::readEvents);
}

ChangeWatcher::~ChangeWatcher()
{
    if (m_descriptor >= 0)
        ::close(m_descriptor);  // the kernel drops every watch with it
}

bool ChangeWatcher::watch(NodeIndex folder, const QByteArray& path)
{
    if (m_descriptor < 0 || m_limitReached)
        return !m_limitReached;
    if (m_byFolder.contains(folder))
        return true;
    if (m_maximum > 0 && m_byFolder.size() >= m_maximum) {
        m_limitReached = true;
        return false;
    }
    const int watch = inotify_add_watch(m_descriptor, path.constData(), watchedEvents);
    if (watch < 0) {
        if (errno == ENOSPC) {
            m_limitReached = true;
            return false;
        }
        return true;  // vanished, not a folder any more, or not readable
    }
    // Two paths to one folder (a bind mount) share a watch: the later one takes it
    const auto earlier = m_byWatch.constFind(watch);
    if (earlier != m_byWatch.cend())
        m_byFolder.remove(*earlier);
    m_byWatch.insert(watch, folder);
    m_byFolder.insert(folder, watch);
    return true;
}

void ChangeWatcher::forget(NodeIndex folder)
{
    const auto found = m_byFolder.constFind(folder);
    if (found == m_byFolder.cend())
        return;
    inotify_rm_watch(m_descriptor, *found);
    m_byWatch.remove(*found);
    m_byFolder.erase(found);
}

void ChangeWatcher::forgetAll()
{
    for (const int watch : std::as_const(m_byFolder))
        inotify_rm_watch(m_descriptor, watch);
    m_byWatch.clear();
    m_byFolder.clear();
    m_limitReached = false;
}

void ChangeWatcher::readEvents()
{
    alignas(inotify_event) char buffer[16384];
    for (;;) {
        const ssize_t length = ::read(m_descriptor, buffer, sizeof buffer);
        if (length <= 0)
            return;
        for (ssize_t offset = 0; offset < length;) {
            const auto* event = reinterpret_cast<const inotify_event*>(buffer + offset);
            offset += static_cast<ssize_t>(sizeof(inotify_event) + event->len);
            if (event->mask & IN_Q_OVERFLOW) {
                emit eventsLost();
                continue;
            }
            const auto found = m_byWatch.constFind(event->wd);
            if (found == m_byWatch.cend())
                continue;
            const NodeIndex folder = *found;
            if (event->mask & IN_IGNORED) {  // the folder is gone, or the watch was removed
                m_byFolder.remove(folder);
                m_byWatch.remove(event->wd);
                continue;
            }
            emit folderChanged(folder);
        }
    }
}
