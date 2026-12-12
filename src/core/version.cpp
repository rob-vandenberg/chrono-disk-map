#include "version.h"

// --- Version ------------------------------------------------------------
// version.cpp 1.0.33

// --- Version history ----------------------------------------------------
// v1.0.33: Copied from Chrono IP Scanner 1.5.132 for Chrono Disk Map
// v0.0.2: Initial release

namespace chrono_disk_map {

QString programVersion()
{
    return QStringLiteral(CHRONO_DISK_MAP_VERSION);
}

} // namespace chrono_disk_map
