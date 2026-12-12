#pragma once

#include <QDBusMessage>
#include <QString>

// --- Version ------------------------------------------------------------
// file_manager.h 0.3.26

// --- Version history ----------------------------------------------------
// v0.3.26: Initial release

// The request to the desktop's file manager (org.freedesktop.FileManager1, ShowItems) to open the folder that holds
// an element, with the element itself selected
QDBusMessage showItemsMessage(const QString& path);
// Opens the folder that holds an element in the file manager with the element selected (SPECIFICATION.md 6.4); when
// no file manager answers on the session bus, opens the folder that holds it the ordinary way
void showInFileManager(const QString& path);
