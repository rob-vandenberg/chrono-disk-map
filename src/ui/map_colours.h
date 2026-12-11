#pragma once

#include <QColor>

// --- Version ------------------------------------------------------------
// map_colours.h 0.0.8

// --- Version history ----------------------------------------------------
// v0.0.8: Initial release

// The colours of one block of the map, from its base colour, its level and the Look settings (SPECIFICATION.md 5.2,
// 14.4): each deeper level is a little darker by "Level contrast"; borders are darker by "Border contrast".
struct BlockColours
{
    QColor fill;        // a file, a closed folder, an open folder's header strip
    QColor background;  // an open folder: the space between its content
    QColor border;
};

// levelContrast and borderContrast are the settings' 0 to 100
BlockColours fileColours(const QColor& base, int level, int levelContrast, int borderContrast);
BlockColours folderColours(const QColor& base, int level, int levelContrast, int borderContrast);
QColor scaled(const QColor& colour, double factor);
