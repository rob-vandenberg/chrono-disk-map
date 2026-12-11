#include "core/applications.h"

#include "core/desktop_entry.h"

#include <QDir>
#include <QDirIterator>
#include <QHash>
#include <QMimeType>
#include <QSet>
#include <algorithm>

// --- Version ------------------------------------------------------------
// applications.cpp 0.1.16

// --- Version history ----------------------------------------------------
// v0.1.16: Initial release

namespace {

// The mimeapps.list files, the most important first: the person's own, the desktop's, the system's
QStringList mimeAppsFiles()
{
    QStringList configFolders;
    QString home = qEnvironmentVariable("XDG_CONFIG_HOME");
    if (home.isEmpty())
        home = QDir::homePath() + QStringLiteral("/.config");
    configFolders << home;
    QString system = qEnvironmentVariable("XDG_CONFIG_DIRS");
    if (system.isEmpty())
        system = QStringLiteral("/etc/xdg");
    configFolders << system.split(QLatin1Char(':'), Qt::SkipEmptyParts);
    QStringList desktops;
    for (const QString& desktop : qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(QLatin1Char(':'), Qt::SkipEmptyParts))
        desktops << desktop.toLower();
    QStringList files;
    for (const QString& folder : configFolders) {
        for (const QString& desktop : desktops)
            files << folder + QLatin1Char('/') + desktop + QStringLiteral("-mimeapps.list");
        files << folder + QStringLiteral("/mimeapps.list");
    }
    for (const QString& folder : dataFolders()) {
        for (const QString& desktop : desktops)
            files << folder + QStringLiteral("/applications/") + desktop + QStringLiteral("-mimeapps.list");
        files << folder + QStringLiteral("/applications/mimeapps.list");
    }
    return files;
}

}

std::vector<Application> installedApplications()
{
    std::vector<Application> applications;
    QSet<QString> seen;
    for (const QString& folder : dataFolders()) {
        const QString root = folder + QStringLiteral("/applications");
        QDirIterator files(root, {QStringLiteral("*.desktop")}, QDir::Files, QDirIterator::Subdirectories);
        while (files.hasNext()) {
            const QString path = files.next();
            // The id: the path below applications/, with "/" as "-" (the desktop entry format)
            const QString id = QDir(root).relativeFilePath(path).replace(QLatin1Char('/'), QLatin1Char('-'));
            if (seen.contains(id))
                continue;
            seen.insert(id);
            DesktopFile file;
            const QString group = QStringLiteral("Desktop Entry");
            if (!file.read(path) || file.value(group, QStringLiteral("Type")) != QStringLiteral("Application")
                || file.value(group, QStringLiteral("Hidden")) == QStringLiteral("true"))
                continue;
            const QString exec = file.value(group, QStringLiteral("Exec"));
            const QString tryExec = file.value(group, QStringLiteral("TryExec"));
            const QStringList words = splitExecLine(exec);
            if (words.isEmpty() || (!tryExec.isEmpty() && !programExists(tryExec)) || !programExists(words.first()))
                continue;
            Application application;
            application.id = id;
            application.name = file.localValue(group, QStringLiteral("Name"));
            application.icon = file.value(group, QStringLiteral("Icon"));
            application.exec = exec;
            application.path = path;
            application.terminal = file.value(group, QStringLiteral("Terminal")) == QStringLiteral("true");
            application.shown = file.value(group, QStringLiteral("NoDisplay")) != QStringLiteral("true");
            application.mimeTypes = file.list(group, QStringLiteral("MimeType"));
            if (!application.name.isEmpty())
                applications.push_back(application);
        }
    }
    std::sort(applications.begin(), applications.end(), [](const Application& left, const Application& right) {
        return left.name.compare(right.name, Qt::CaseInsensitive) < 0;
    });
    return applications;
}

std::vector<Application> applicationsFor(const QMimeType& mimeType, const std::vector<Application>& installed)
{
    QHash<QString, const Application*> byId;
    for (const Application& application : installed)
        byId.insert(application.id, &application);
    // The kind itself, then what it is a kind of (a C file is also text), but not "any file" at all
    QStringList kinds{mimeType.name()};
    for (const QString& ancestor : mimeType.allAncestors())
        if (ancestor != QStringLiteral("application/octet-stream"))
            kinds << ancestor;
    kinds += mimeType.aliases();

    // The files from the most important on: a removal in a file acts on that file and the ones after it, never on
    // what a more important file (the person's own) set
    // The default from whichever file sets it comes first; then the added programs
    QStringList order;
    QSet<QString> removed;
    QStringList added;
    for (const QString& path : mimeAppsFiles()) {
        DesktopFile file;
        if (!file.read(path))
            continue;
        for (const QString& kind : kinds)
            for (const QString& id : file.list(QStringLiteral("Removed Associations"), kind))
                removed.insert(id);
        for (const QString& kind : kinds) {
            for (const QString& id : file.list(QStringLiteral("Default Applications"), kind))
                if (!order.contains(id) && !removed.contains(id))
                    order << id;
            for (const QString& id : file.list(QStringLiteral("Added Associations"), kind))
                if (!added.contains(id) && !removed.contains(id))
                    added << id;
        }
    }
    for (const QString& id : added)
        if (!order.contains(id))
            order << id;
    // Then the programs that name the kind themselves, unless a file removed them
    for (const QString& kind : kinds)
        for (const Application& application : installed)
            if (application.mimeTypes.contains(kind) && !order.contains(application.id)
                && !removed.contains(application.id))
                order << application.id;
    // Two desktop files of one program (a package and a Flatpak of it) show once, the first of them
    std::vector<Application> result;
    QSet<QString> names;
    for (const QString& id : order) {
        if (!byId.contains(id) || names.contains(byId.value(id)->name))
            continue;
        names.insert(byId.value(id)->name);
        result.push_back(*byId.value(id));
    }
    return result;
}
