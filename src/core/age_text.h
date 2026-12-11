#pragma once

#include <QString>
#include <QtGlobal>

// --- Version ------------------------------------------------------------
// age_text.h 0.0.9

// --- Version history ----------------------------------------------------
// v0.0.9: Initial release

// How long ago a moment was, as the tooltip writes it (SPECIFICATION.md 5.3.2): "5 minutes ago", "2 days ago",
// "3 years ago", "1 hour ago", "just now".
QString ageText(qint64 secondsAgo);
