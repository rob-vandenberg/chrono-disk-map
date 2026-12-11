#pragma once

#include <QString>
#include <QStringList>
#include <vector>

class QMimeType;

// --- Version ------------------------------------------------------------
// applications.h 0.1.16

// --- Version history ----------------------------------------------------
// v0.1.16: Initial release

// A program installed with a desktop entry (freedesktop.org), as "Open with" offers it.
struct Application
{
    QString id;                 // the desktop file's id, such as "org.kde.dolphin.desktop"
    QString name;               // in the language of the person
    QString icon;
    QString exec;
    QString path;               // the desktop file
    bool terminal = false;      // runs in a terminal
    bool shown = true;          // NoDisplay is not set: listed under "Other Application..."
    QStringList mimeTypes;
};

// Every installed program, by its name; a desktop file of the person's own hides the system's of the same id
std::vector<Application> installedApplications();

// The programs for a kind of file, the default one first (the mimeapps.list files and the programs' own MimeType),
// those the person removed left out; from the list of installedApplications()
std::vector<Application> applicationsFor(const QMimeType& mimeType, const std::vector<Application>& installed);
