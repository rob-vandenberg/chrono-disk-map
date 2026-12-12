#include "core/folder_reader.h"

#include "core/mount_table.h"

#include <QFile>
#include <algorithm>
#include <cerrno>
#include <vector>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <unistd.h>

// --- Version ------------------------------------------------------------
// folder_reader.cpp 0.3.23

// --- Version history ----------------------------------------------------
// v0.3.23: An entry that cannot be looked at is named itself; a refusal that is expected on Linux is marked
// v0.0.4: Initial release

namespace {

quint32 clampTime(qint64 seconds)
{
    if (seconds < 0)
        return 0;
    if (seconds > 0xffffffffLL)
        return 0xffffffffu;
    return static_cast<quint32>(seconds);
}

bool userMayWrite(const struct statx& status)
{
    static const uid_t user = geteuid();
    if (user == 0)
        return true;
    if (status.stx_uid == user)
        return status.stx_mode & S_IWUSR;
    static const std::vector<gid_t> groups = [] {
        std::vector<gid_t> list(static_cast<std::size_t>(std::max(getgroups(0, nullptr), 0)) + 1);
        const int count = getgroups(static_cast<int>(list.size()) - 1, list.data());
        list.resize(static_cast<std::size_t>(std::max(count, 0)));
        list.push_back(getegid());
        return list;
    }();
    if (std::find(groups.begin(), groups.end(), status.stx_gid) != groups.end())
        return status.stx_mode & S_IWGRP;
    return status.stx_mode & S_IWOTH;
}

void fillEntry(const struct statx& status, const char* name, EntryData& entry)
{
    entry.name = QByteArray(name);
    const unsigned mode = status.stx_mode;
    if (S_ISDIR(mode))
        entry.flags |= NodeFlag::folder;
    if (S_ISLNK(mode))
        entry.flags |= NodeFlag::symbolicLink;
    if (name[0] == '.')
        entry.flags |= NodeFlag::hidden;
    if (!userMayWrite(status))
        entry.flags |= NodeFlag::readOnly;
    if (S_ISREG(mode) && (mode & (S_IXUSR | S_IXGRP | S_IXOTH)))
        entry.flags |= NodeFlag::executable;
    entry.size = static_cast<qint64>(status.stx_size);
    entry.diskSize = static_cast<qint64>(status.stx_blocks) * 512;
    entry.modifyTime = clampTime(status.stx_mtime.tv_sec);
    entry.accessTime = clampTime(status.stx_atime.tv_sec);
    // "create": the birth time where the file system keeps it, otherwise the status change time (chapter 16.8)
    entry.createTime = (status.stx_mask & STATX_BTIME) ? clampTime(status.stx_btime.tv_sec)
                                                        : clampTime(status.stx_ctime.tv_sec);
}

constexpr unsigned statxMask = STATX_BASIC_STATS | STATX_BTIME;
constexpr int statxFlags = AT_SYMLINK_NOFOLLOW | AT_NO_AUTOMOUNT | AT_STATX_DONT_SYNC;

bool isRefusal(int error)
{
    return error == EACCES || error == EPERM;
}

// A refusal of something that belongs to root or another user is what Linux does; only a refusal of what is the
// person's own is news
bool belongsToSomeoneElse(int folder, const char* name)
{
    struct statx status {};
    if (statx(folder, name, AT_SYMLINK_NOFOLLOW | AT_NO_AUTOMOUNT, STATX_UID, &status) != 0)
        return false;
    return status.stx_uid != geteuid();
}

}  // namespace

quint64 deviceNumber(unsigned major, unsigned minor)
{
    return static_cast<quint64>(makedev(major, minor));
}

bool readStartPlace(const QByteArray& path, EntryData& entry, quint64& device, QString& error)
{
    struct statx status {};
    // The start place itself may be reached through a symbolic link; what it points to is scanned
    if (statx(AT_FDCWD, path.constData(), AT_NO_AUTOMOUNT, statxMask, &status) != 0) {
        error = QString::fromLocal8Bit(std::strerror(errno));
        return false;
    }
    if (!S_ISDIR(status.stx_mode)) {
        error = QStringLiteral("Not a folder");
        return false;
    }
    const int folder = open(path.constData(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (folder < 0) {
        error = QString::fromLocal8Bit(std::strerror(errno));
        return false;
    }
    close(folder);
    fillEntry(status, path.constData(), entry);
    entry.name = path;
    entry.flags &= static_cast<quint16>(~NodeFlag::hidden);
    device = deviceNumber(status.stx_dev_major, status.stx_dev_minor);
    return true;
}

FolderListing readFolder(NodeIndex folder, const QByteArray& path, const MountTable& mounts, bool startPlace)
{
    FolderListing listing;
    listing.folder = folder;
    listing.path = path;
    // The start place may be reached through a symbolic link (on some systems "/home" is one); no folder below it is
    const int descriptor = open(path.constData(), O_RDONLY | O_DIRECTORY | O_CLOEXEC | (startPlace ? 0 : O_NOFOLLOW));
    if (descriptor < 0) {
        const int error = errno;
        listing.unreadable = true;
        listing.error = QString::fromLocal8Bit(std::strerror(error));
        listing.refusalExpected = isRefusal(error) && belongsToSomeoneElse(AT_FDCWD, path.constData());
        return listing;
    }
    DIR* stream = fdopendir(descriptor);
    if (!stream) {
        listing.unreadable = true;
        listing.error = QString::fromLocal8Bit(std::strerror(errno));
        close(descriptor);
        return listing;
    }
    const QByteArray prefix = path.endsWith('/') ? path : path + '/';
    int readError = 0;
    int entryError = 0;
    const bool searchable = faccessat(AT_FDCWD, path.constData(), X_OK, AT_EACCESS) == 0;
    for (;;) {
        errno = 0;  // readdir leaves errno alone at the end of the folder, and sets it only on a failure
        const dirent* item = readdir(stream);
        if (!item) {
            readError = errno;
            break;
        }
        const char* name = item->d_name;
        if (std::strcmp(name, ".") == 0 || std::strcmp(name, "..") == 0)
            continue;
        struct statx status {};
        if (statx(descriptor, name, statxFlags, statxMask, &status) != 0) {
            const int error = errno;
            // An entry that vanished while the folder was read is simply gone
            if (error == ENOENT)
                continue;
            // A folder that may be listed but not entered cannot be read; otherwise the entry itself refuses us
            // (a mount only its owner may open, such as a cloud drive), and the folder was read
            if (!searchable) {
                if (entryError == 0)
                    entryError = error;
                continue;
            }
            const QByteArray entryPath = prefix + name;
            const bool expected = isRefusal(error)
                                  && (mounts.mountAt(entryPath) != nullptr || belongsToSomeoneElse(descriptor, name));
            listing.entryProblems.push_back({QByteArray(name), QString::fromLocal8Bit(std::strerror(error)), expected});
            continue;
        }
        EntryData entry;
        fillEntry(status, name, entry);
        const bool isFolder = S_ISDIR(status.stx_mode);
        listing.devices.push_back(deviceNumber(status.stx_dev_major, status.stx_dev_minor));
        const bool linked = !isFolder && status.stx_nlink > 1;
        listing.hardLinkKeys.push_back(linked ? static_cast<quint64>(status.stx_ino) : 0);
        listing.isMountPoint.push_back(isFolder && mounts.mountAt(prefix + name) != nullptr);
        listing.entries.push_back(std::move(entry));
    }
    if (readError == 0)
        readError = entryError;
    if (readError != 0) {  // the folder could be opened but not read to its end
        listing.unreadable = true;
        listing.error = QString::fromLocal8Bit(std::strerror(readError));
        listing.refusalExpected = isRefusal(readError) && belongsToSomeoneElse(AT_FDCWD, path.constData());
    }
    closedir(stream);
    return listing;
}
