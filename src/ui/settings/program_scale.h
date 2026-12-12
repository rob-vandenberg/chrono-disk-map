#pragma once

#include <QFont>
#include <QObject>

#include <functional>

// --- Version ------------------------------------------------------------
// program_scale.h 1.0.28

// --- Version history ----------------------------------------------------
// v1.0.28: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 9.3.4, 10.3)
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_disk_map {

// How large the program draws itself, in percent of the size the desktop uses.
inline constexpr int smallestProgramScale = 50;
inline constexpr int largestProgramScale = 200;
inline constexpr int programScaleStep = 5;

// Within the limits and on a step.
int validProgramScale(int percent);
// Puts it in use at once, on every window.
void setProgramScale(int percent);
int programScale();

// A size at 100%, as large as the scale in use draws it: rounded once, and never less than one pixel where it was
// something at all.
int scaledSize(double size);
// A font at 100%, as large as the scale in use draws it: the size it is drawn in at 100%, times the scale, exactly.
QFont scaledFont(const QFont& atFullSize);
// The font of the program at 100%.
QFont programFontAtFullSize();

// Tells what is not told by the fonts and the style that the scale changed.
class ProgramScaleNotifier : public QObject
{
    Q_OBJECT

public:
    static ProgramScaleNotifier& instance();

signals:
    void changed();
};

// Runs apply now, and again at every change of the scale for as long as owner lives.
void whenScaled(QObject* owner, const std::function<void()>& apply);

} // namespace chrono_disk_map
