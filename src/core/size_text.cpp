#include "core/size_text.h"

#include <array>

// --- Version ------------------------------------------------------------
// size_text.cpp 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release

QString sizeText(qint64 bytes)
{
    if (bytes < 0)
        bytes = 0;
    if (bytes < 1024)
        return QString::number(bytes) + QStringLiteral("b");
    const qint64 kilobytes = (bytes + 512) / 1024;
    if (kilobytes < 1024)
        return QString::number(kilobytes) + QStringLiteral("KB");

    static const std::array<const char*, 3> units = {"MB", "GB", "TB"};
    double value = static_cast<double>(bytes) / (1024.0 * 1024.0);
    std::size_t unit = 0;
    // A value that would be written as 1024.0 of one unit is written as 1.0 of the next one
    while (unit + 1 < units.size() && value >= 1023.95) {
        value /= 1024.0;
        ++unit;
    }
    return QString::number(value, 'f', 1) + QLatin1String(units[unit]);
}
