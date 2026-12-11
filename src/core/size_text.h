#pragma once

#include <QString>
#include <QtGlobal>

// --- Version ------------------------------------------------------------
// size_text.h 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release

// A size as the map writes it (SPECIFICATION.md 5.2.6), in units of 1024: "0b", "936KB", "1000KB", "1.3MB",
// "20.7GB", "1.2TB".
QString sizeText(qint64 bytes);
