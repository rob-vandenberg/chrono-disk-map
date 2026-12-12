#include "core/age_text.h"

#include <QCoreApplication>

#include <array>

// --- Version ------------------------------------------------------------
// age_text.cpp 1.0.29

// --- Version history ----------------------------------------------------
// v1.0.29: Every age through the translation call, with the plural form of each unit
// v0.0.9: Initial release

QString ageText(qint64 secondsAgo)
{
    // Each unit with its own plural form in every language (application-requirements.md 8.3 item 3)
    struct Unit
    {
        qint64 seconds;
        const char* words;
    };
    static const std::array<Unit, 6> units = {{{365LL * 24 * 3600, QT_TRANSLATE_N_NOOP("AgeText", "%n year(s) ago")},
                                               {30LL * 24 * 3600, QT_TRANSLATE_N_NOOP("AgeText", "%n month(s) ago")},
                                               {7LL * 24 * 3600, QT_TRANSLATE_N_NOOP("AgeText", "%n week(s) ago")},
                                               {24LL * 3600, QT_TRANSLATE_N_NOOP("AgeText", "%n day(s) ago")},
                                               {3600, QT_TRANSLATE_N_NOOP("AgeText", "%n hour(s) ago")},
                                               {60, QT_TRANSLATE_N_NOOP("AgeText", "%n minute(s) ago")}}};
    if (secondsAgo >= 60) {
        for (const Unit& unit : units) {
            if (secondsAgo >= unit.seconds)
                return QCoreApplication::translate("AgeText", unit.words, nullptr, static_cast<int>(secondsAgo / unit.seconds));
        }
    }
    return QCoreApplication::translate("AgeText", "just now");
}
