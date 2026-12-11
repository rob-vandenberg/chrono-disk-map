#pragma once

#include <QString>
#include <vector>

class QMimeType;

// --- Version ------------------------------------------------------------
// service_menus.h 0.1.16

// --- Version history ----------------------------------------------------
// v0.1.16: Initial release

// An action an installed program adds to the file manager's menu with a description file (KDE's service menus, in
// kio/servicemenus and kservices5/ServiceMenus).
struct ServiceAction
{
    QString name;
    QString icon;
    QString exec;
    QString submenu;            // X-KDE-Submenu: the submenu it belongs in; empty: the common "Actions"
    bool topLevel = false;      // X-KDE-Priority=TopLevel: in the menu itself
    QString file;               // the description file
};

// The actions for one element, in the order of their files' names: those whose kinds fit the element, which work on
// one element of the local disk, and whose programs are installed. Files of the person's own must be executable, as
// KDE asks, so a file put there by someone else does nothing.
std::vector<ServiceAction> serviceActionsFor(const QMimeType& mimeType, bool isFolder);

// Whether a kind written in a description file ("image/*", "all/allfiles", "inode/directory") fits an element
bool serviceKindFits(const QString& pattern, const QMimeType& mimeType, bool isFolder);
