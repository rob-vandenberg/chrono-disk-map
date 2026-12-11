#include "core/service_menus.h"

#include "core/desktop_entry.h"

#include <QDir>
#include <QFileInfo>
#include <QMap>
#include <QMimeType>
#include <QSet>

// --- Version ------------------------------------------------------------
// service_menus.cpp 0.1.16

// --- Version history ----------------------------------------------------
// v0.1.16: Initial release

bool serviceKindFits(const QString& pattern, const QMimeType& mimeType, bool isFolder)
{
    if (pattern == QStringLiteral("all/all"))
        return true;
    if (pattern == QStringLiteral("all/allfiles"))
        return !isFolder;
    if (pattern.endsWith(QStringLiteral("/*")))
        return mimeType.name().startsWith(pattern.chopped(1));
    return mimeType.name() == pattern || mimeType.inherits(pattern);
}

std::vector<ServiceAction> serviceActionsFor(const QMimeType& mimeType, bool isFolder)
{
    // The person's own folder first: a file there of the same name hides the system's
    QMap<QString, QFileInfo> files;
    const QStringList folders = dataFolders();
    for (int index = static_cast<int>(folders.size()) - 1; index >= 0; --index) {
        for (const QString& place : {QStringLiteral("/kservices5/ServiceMenus"), QStringLiteral("/kio/servicemenus")}) {
            const QDir folder(folders[index] + place);
            for (const QFileInfo& info : folder.entryInfoList({QStringLiteral("*.desktop")}, QDir::Files))
                files.insert(info.fileName(), info);
        }
    }
    const QString home = folders.first();
    const QString group = QStringLiteral("Desktop Entry");
    std::vector<ServiceAction> actions;
    for (const QFileInfo& info : files) {
        if (info.absoluteFilePath().startsWith(home + QLatin1Char('/')) && !info.isExecutable())
            continue;
        DesktopFile file;
        if (!file.read(info.absoluteFilePath()) || file.value(group, QStringLiteral("Hidden")) == QStringLiteral("true"))
            continue;
        // Kinds: MimeType, or the old ServiceTypes that also holds them
        QStringList kinds = file.list(group, QStringLiteral("MimeType"));
        for (const QString& kind : file.list(group, QStringLiteral("ServiceTypes"), QLatin1Char(',')))
            if (kind.contains(QLatin1Char('/')) && !kind.startsWith(QStringLiteral("KonqPopupMenu/")))
                kinds << kind;
        bool fits = false;
        for (const QString& kind : kinds)
            fits = fits || serviceKindFits(kind, mimeType, isFolder);
        for (const QString& kind : file.list(group, QStringLiteral("ExcludeServiceTypes"), QLatin1Char(',')))
            if (serviceKindFits(kind, mimeType, isFolder))
                fits = false;
        if (!fits)
            continue;
        // One element of the local disk
        const QStringList protocols = file.list(group, QStringLiteral("X-KDE-Protocols"), QLatin1Char(','));
        if (!protocols.isEmpty() && !protocols.contains(QStringLiteral("file")))
            continue;
        const QStringList counts = file.list(group, QStringLiteral("X-KDE-RequiredNumberOfUrls"), QLatin1Char(','));
        if (!counts.isEmpty() && !counts.contains(QStringLiteral("1")))
            continue;
        const QString minimum = file.value(group, QStringLiteral("X-KDE-MinNumberOfUrls"));
        if (!minimum.isEmpty() && minimum.toInt() > 1)
            continue;
        const QString tryExec = file.value(group, QStringLiteral("TryExec"));
        if (!tryExec.isEmpty() && !programExists(tryExec))
            continue;
        const QString submenu = file.localValue(group, QStringLiteral("X-KDE-Submenu"));
        const bool topLevel = file.value(group, QStringLiteral("X-KDE-Priority")) == QStringLiteral("TopLevel");
        for (const QString& id : file.list(group, QStringLiteral("Actions"))) {
            const QString actionGroup = QStringLiteral("Desktop Action ") + id;
            if (!file.hasGroup(actionGroup) || file.value(actionGroup, QStringLiteral("NoDisplay")) == QStringLiteral("true"))
                continue;
            ServiceAction action;
            action.name = file.localValue(actionGroup, QStringLiteral("Name"));
            action.icon = file.value(actionGroup, QStringLiteral("Icon"));
            action.exec = file.value(actionGroup, QStringLiteral("Exec"));
            action.submenu = submenu;
            action.topLevel = topLevel && submenu.isEmpty();
            action.file = info.absoluteFilePath();
            const QString actionTryExec = file.value(actionGroup, QStringLiteral("TryExec"));
            const QStringList words = splitExecLine(action.exec);
            if (action.name.isEmpty() || words.isEmpty() || !programExists(words.first())
                || (!actionTryExec.isEmpty() && !programExists(actionTryExec)))
                continue;
            actions.push_back(action);
        }
    }
    return actions;
}
