#pragma once

#include <QColor>
#include <QPalette>

// --- Version ------------------------------------------------------------
// theme.h 1.0.41

// --- Version history ----------------------------------------------------
// v1.0.41: Copied whole from Chrono IP Scanner (scaled_style 1.5.134): the whole slider in the named colours
//          slider_fill, slider_handle and slider_tick; a slider as tall as its handle reaches (10.3, 9.3)
// v1.0.28: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 9.3.4, 10.3)
// v1.5.131: The 48 named colours of application-requirements.md (APPLICATION-REQUIREMENTS.md 3.9.2), changelist CO
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_disk_map {

enum class Theme { System, Light, Dark };

QString themeName(Theme theme);
Theme themeFromName(const QString& name);

// What the choice comes to now. A system that does not say counts as light.
bool isDark(Theme theme);

// The program's own colours, the same in every Chrono program (APPLICATION-REQUIREMENTS.md, section 3.9.2), by
// name. Every colour the program draws comes from here.
enum class ThemeColour {
    Window,
    WindowText,
    Base,
    AlternateBase,
    Text,
    Placeholder,
    DisabledText,
    Button,
    ButtonTop,
    ButtonBottom,
    ButtonPressed,
    ButtonBorder,
    ButtonText,
    FieldBorder,
    ViewBorder,
    Frame,
    HeaderTop,
    HeaderBottom,
    HeaderBorder,
    Highlight,
    HighlightedText,
    Focus,
    TooltipBase,
    TooltipText,
    Link,
    LinkVisited,
    BrightText,
    Light,
    Midlight,
    Mid,
    Dark,
    Shadow,
    ScrollbarGroove,
    ScrollbarHandle,
    ScrollbarHandleHover,
    SliderGroove,
    SliderFill,
    SliderHandle,
    SliderTick,
    IndicatorBorder,
    IndicatorFill,
    IndicatorMark,
    MenuBase,
    Separator,
    Icon,
    IconFolder,
    IconInformation,
    IconWarning,
    IconCritical,
    IconOnColour,
    Danger,
};

// The colour of that name in the theme in use (useDarkColours).
QColor themeColour(ThemeColour name);
// The colour of that name in the dark or the light theme.
QColor themeColour(ThemeColour name, bool dark);
// Which of the two themes themeColour() answers from: set whenever the theme is shown.
void useDarkColours(bool dark);
bool usesDarkColours();

// The colors of every window, built from the named colours.
QPalette lightPalette();
QPalette darkPalette();

} // namespace chrono_disk_map
