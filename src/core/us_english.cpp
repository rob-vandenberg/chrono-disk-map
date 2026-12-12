#include "core/us_english.h"

#include <QCoreApplication>
#include <QTranslator>

// --- Version ------------------------------------------------------------
// us_english.cpp 1.0.29

// --- Version history ----------------------------------------------------
// v1.0.29: Initial release

void installUsEnglish()
{
    static QTranslator usEnglish;
    if (usEnglish.isEmpty() && usEnglish.load(QStringLiteral(":/i18n/chrono-disk-map_en_US")))
        QCoreApplication::installTranslator(&usEnglish);
}
