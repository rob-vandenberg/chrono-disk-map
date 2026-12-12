#include "toolbar_icon.h"

#include <QApplication>
#include <QPalette>

// --- Version ------------------------------------------------------------
// toolbar_icon.cpp 1.0.28

// --- Version history ----------------------------------------------------
// v1.0.28: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 9.3.4, 10.3)
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_disk_map {

QIcon toolbarIcon(const QString& name)
{
    const bool dark = QApplication::palette().color(QPalette::Window).lightness() < 128;
    return QIcon(QStringLiteral(":/art/icons-%1/%2.svg").arg(dark ? QStringLiteral("dark") : QStringLiteral("light"), name));
}

} // namespace chrono_disk_map
