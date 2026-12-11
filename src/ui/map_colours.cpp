#include "ui/map_colours.h"

#include <algorithm>

// --- Version ------------------------------------------------------------
// map_colours.cpp 0.0.8

// --- Version history ----------------------------------------------------
// v0.0.8: Initial release

namespace {

double levelFactor(int level, int levelContrast)
{
    // At the default of 20 %: the focus 1.0, its children 0.96, then 0.88, 0.80, ... never below 0.35
    if (level <= 0)
        return 1.0;
    const double step = levelContrast * 0.004;
    return std::max(0.35, 1.0 - step * (level - 0.5));
}

}  // namespace

QColor scaled(const QColor& colour, double factor)
{
    auto channel = [factor](int value) { return std::clamp(static_cast<int>(value * factor + 0.5), 0, 255); };
    return QColor(channel(colour.red()), channel(colour.green()), channel(colour.blue()));
}

BlockColours fileColours(const QColor& base, int level, int levelContrast, int borderContrast)
{
    BlockColours colours;
    colours.fill = scaled(base, levelFactor(level, levelContrast));
    colours.background = colours.fill;
    colours.border = scaled(colours.fill, 1.0 - borderContrast * 0.0055);  // 55 %: 0.70
    return colours;
}

BlockColours folderColours(const QColor& base, int level, int levelContrast, int borderContrast)
{
    BlockColours colours;
    colours.fill = scaled(base, levelFactor(level, levelContrast));
    colours.background = scaled(colours.fill, 0.80);
    colours.border = scaled(colours.fill, 1.0 - borderContrast * 0.008);  // 55 %: 0.56
    return colours;
}
