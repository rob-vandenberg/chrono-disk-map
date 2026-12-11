#include "core/age_text.h"

#include <array>

// --- Version ------------------------------------------------------------
// age_text.cpp 0.0.9

// --- Version history ----------------------------------------------------
// v0.0.9: Initial release

QString ageText(qint64 secondsAgo)
{
    if (secondsAgo < 60)
        return QStringLiteral("just now");
    struct Unit
    {
        qint64 seconds;
        const char* name;
    };
    static const std::array<Unit, 6> units = {{{365LL * 24 * 3600, "year"},
                                               {30LL * 24 * 3600, "month"},
                                               {7LL * 24 * 3600, "week"},
                                               {24LL * 3600, "day"},
                                               {3600, "hour"},
                                               {60, "minute"}}};
    for (const Unit& unit : units) {
        if (secondsAgo >= unit.seconds) {
            const qint64 count = secondsAgo / unit.seconds;
            return QStringLiteral("%1 %2%3 ago").arg(count).arg(QLatin1String(unit.name))
                .arg(count == 1 ? QString() : QStringLiteral("s"));
        }
    }
    return QStringLiteral("just now");
}
