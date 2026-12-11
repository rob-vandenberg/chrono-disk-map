#pragma once

#include <QString>

class QMimeData;

// --- Version ------------------------------------------------------------
// file_clipboard.h 0.1.16

// --- Version history ----------------------------------------------------
// v0.1.16: Initial release

// An element on the clipboard as file managers read it (SPECIFICATION.md 6.5): its address, KDE's mark for a cut and
// GNOME's form, so Paste in Dolphin, Nautilus or any other file manager copies or moves it.
QMimeData* fileMimeData(const QString& path, bool cut);
// Puts an element on the clipboard
void copyFileToClipboard(const QString& path, bool cut);
