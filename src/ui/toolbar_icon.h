#pragma once

#include <QIcon>
#include <QString>

// --- Version ------------------------------------------------------------
// toolbar_icon.h 1.0.28

// --- Version history ----------------------------------------------------
// v1.0.28: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 9.3.4, 10.3)
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_disk_map {

// The size the icons are drawn for in art/icons-*/, in pixels at 100% (Chrono Rename's D-027): shown at exactly this size they need
// no scaling and every line falls on whole pixels.
inline constexpr int iconPixels = 24;

// One of the program's own icons, in the colors of the theme in use: art/icons-light or art/icons-dark.
QIcon toolbarIcon(const QString& name);

} // namespace chrono_disk_map
