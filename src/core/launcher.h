#pragma once

#include "core/applications.h"
#include "core/service_menus.h"

#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// launcher.h 0.1.16

// --- Version history ----------------------------------------------------
// v0.1.16: Initial release

// Starting other programs for an element of the map (SPECIFICATION.md 6.5). Each returns false when the program
// could not be started.

// The terminal of the desktop, as a command: the one KDE is set to use, or the first installed of konsole,
// gnome-terminal, xfce4-terminal and xterm; empty when there is none
QStringList terminalCommand();
// A terminal in a folder
bool openTerminalIn(const QString& folder);
// A program with an element, in a terminal when its desktop entry says so
bool launchApplication(const Application& application, const QString& path);
// An action of an installed program's description file with an element
bool launchServiceAction(const ServiceAction& action, const QString& path);

// The archive tools (Ark, or File Roller on GNOME): what is installed decides what the menu offers
enum class ArchiveTool { none, ark, fileRoller };
ArchiveTool archiveTool();
// Whether an element is an archive an archive tool can unpack, by its kind
bool isArchive(const QString& mimeTypeName);
// Packs an element into an archive next to it; suffix "zip" or "tar.gz" (Ark), or File Roller's own window
bool compress(ArchiveTool tool, const QString& path, const QString& suffix);
// Unpacks an archive into a folder next to it
bool extractHere(ArchiveTool tool, const QString& path);

// KDE Connect: the paired devices within reach, as (id, name); empty when KDE Connect is not installed or none
// are reachable
QList<QPair<QString, QString>> reachableDevices();
// The command that lists them, and the reading of its answer, for asking without waiting
QStringList reachableDevicesCommand();
QList<QPair<QString, QString>> parseDevices(const QByteArray& output);
bool sendToDevice(const QString& deviceId, const QString& path);
