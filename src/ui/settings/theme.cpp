#include "settings/theme.h"

#include <QGuiApplication>
#include <QStyleHints>

#include <array>
#include <utility>

// --- Version ------------------------------------------------------------
// theme.cpp 2.0.49

// --- Version history ----------------------------------------------------
// v2.0.49: The scroll bar groove in the colour of lists and fields: #1a1c1f dark, #ffffff light
// v1.0.41: Copied whole from Chrono IP Scanner (scaled_style 1.5.134): the whole slider in the named colours
//          slider_fill, slider_handle and slider_tick; a slider as tall as its handle reaches (10.3, 9.3)
// v1.0.28: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 9.3.4, 10.3)
// v1.5.131: The 48 named colours of APPLICATION-REQUIREMENTS.md 3.9.2; the palette built from them (changelist CO)
// v0.0.3: Initial release, adapted from Chrono Rename

namespace chrono_disk_map {

namespace {

constexpr int colourCount = static_cast<int>(ThemeColour::Danger) + 1;
using Colours = std::array<QRgb, colourCount>;

// In the order of ThemeColour.
constexpr Colours darkColours{
    0xff202326, // window
    0xfffcfcfc, // window_text
    0xff1a1c1f, // base
    0xff1d1f22, // alternate_base
    0xfffcfcfc, // text
    0xffa1a9b1, // placeholder
    0xff6e7175, // disabled_text
    0xff292c30, // button
    0xff3d4044, // button_top
    0xff34373a, // button_bottom
    0xff1e5774, // button_pressed
    0xff505357, // button_border
    0xfffcfcfc, // button_text
    0xff505357, // field_border
    0xff191b1d, // view_border
    0xff303336, // frame
    0xff37393d, // header_top
    0xff323538, // header_bottom
    0xff4f5154, // header_border
    0xff3daee9, // highlight
    0xfffcfcfc, // highlighted_text
    0xff3daee9, // focus
    0xff292c30, // tooltip_base
    0xfffcfcfc, // tooltip_text
    0xff1d99f3, // link
    0xff9b59b6, // link_visited
    0xffda4453, // bright_text
    0xff3c3f43, // light
    0xff33363a, // midlight
    0xff1a1c1e, // mid
    0xff0f1012, // dark
    0xff000000, // shadow
    0xff1a1c1f, // scrollbar_groove
    0xff4e5155, // scrollbar_handle
    0xff3daee9, // scrollbar_handle_hover
    0xff4e5155, // slider_groove
    0xff3daee9, // slider_fill
    0xff35383b, // slider_handle
    0xff4e5155, // slider_tick
    0xff8e9093, // indicator_border
    0xff1a1c1f, // indicator_fill
    0xff3daee9, // indicator_mark
    0xff292c30, // menu_base
    0xff3c3f43, // separator
    0xfffcfcfc, // icon
    0xff3daee9, // icon_folder
    0xff3daee9, // icon_information
    0xfff67400, // icon_warning
    0xffda4453, // icon_critical
    0xffffffff, // icon_on_colour
    0xffd9302c, // danger
};

constexpr Colours lightColours{
    0xffeff0f1, // window
    0xff232629, // window_text
    0xffffffff, // base
    0xfff7f7f7, // alternate_base
    0xff232629, // text
    0xff707d8a, // placeholder
    0xffa0a4a8, // disabled_text
    0xfffcfcfc, // button
    0xfffcfcfc, // button_top
    0xfff0f0f1, // button_bottom
    0xffa3d4fa, // button_pressed
    0xffb8babc, // button_border
    0xff232629, // button_text
    0xffb8babc, // field_border
    0xffb8babc, // view_border
    0xffc6c8ca, // frame
    0xfff3f4f5, // header_top
    0xffe3e5e7, // header_bottom
    0xffc6c8ca, // header_border
    0xff3daee9, // highlight
    0xffffffff, // highlighted_text
    0xff3daee9, // focus
    0xfff7f7f7, // tooltip_base
    0xff232629, // tooltip_text
    0xff2980b9, // link
    0xff7f8c8d, // link_visited
    0xffda4453, // bright_text
    0xffffffff, // light
    0xfff7f7f7, // midlight
    0xffc6c8ca, // mid
    0xff888e93, // dark
    0xff474a4c, // shadow
    0xffffffff, // scrollbar_groove
    0xffb8babc, // scrollbar_handle
    0xff3daee9, // scrollbar_handle_hover
    0xffc6c8ca, // slider_groove
    0xff3daee9, // slider_fill
    0xffffffff, // slider_handle
    0xff1e1e1e, // slider_tick
    0xff8c9196, // indicator_border
    0xffffffff, // indicator_fill
    0xff3daee9, // indicator_mark
    0xffffffff, // menu_base
    0xffd1d3d5, // separator
    0xff232629, // icon
    0xff3daee9, // icon_folder
    0xff3daee9, // icon_information
    0xfff67400, // icon_warning
    0xffda4453, // icon_critical
    0xffffffff, // icon_on_colour
    0xffd9302c, // danger
};

bool darkInUse = false;

QPalette makePalette(bool dark)
{
    const auto colour = [dark](ThemeColour name) { return themeColour(name, dark); };
    QPalette palette;
    const std::pair<QPalette::ColorRole, ThemeColour> roles[] = {
        {QPalette::Window, ThemeColour::Window},
        {QPalette::WindowText, ThemeColour::WindowText},
        {QPalette::Base, ThemeColour::Base},
        {QPalette::AlternateBase, ThemeColour::AlternateBase},
        {QPalette::Text, ThemeColour::Text},
        {QPalette::PlaceholderText, ThemeColour::Placeholder},
        {QPalette::Button, ThemeColour::Button},
        {QPalette::ButtonText, ThemeColour::ButtonText},
        {QPalette::BrightText, ThemeColour::BrightText},
        {QPalette::Highlight, ThemeColour::Highlight},
        {QPalette::HighlightedText, ThemeColour::HighlightedText},
        {QPalette::Link, ThemeColour::Link},
        {QPalette::LinkVisited, ThemeColour::LinkVisited},
        {QPalette::ToolTipBase, ThemeColour::TooltipBase},
        {QPalette::ToolTipText, ThemeColour::TooltipText},
        {QPalette::Light, ThemeColour::Light},
        {QPalette::Midlight, ThemeColour::Midlight},
        {QPalette::Mid, ThemeColour::Mid},
        {QPalette::Dark, ThemeColour::Dark},
        {QPalette::Shadow, ThemeColour::Shadow},
        {QPalette::Accent, ThemeColour::Highlight},
    };
    for (const auto& [role, name] : roles) {
        palette.setColor(role, colour(name));
    }
    for (const QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        palette.setColor(QPalette::Disabled, role, colour(ThemeColour::DisabledText));
    }
    return palette;
}

} // namespace

QString themeName(Theme theme)
{
    return theme == Theme::Light ? QStringLiteral("light")
         : theme == Theme::Dark  ? QStringLiteral("dark")
                                 : QStringLiteral("system");
}

Theme themeFromName(const QString& name)
{
    return name == QLatin1String("light") ? Theme::Light
         : name == QLatin1String("dark")  ? Theme::Dark
                                          : Theme::System;
}

bool isDark(Theme theme)
{
    return theme == Theme::System ? QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark
                                  : theme == Theme::Dark;
}

QColor themeColour(ThemeColour name, bool dark)
{
    return QColor((dark ? darkColours : lightColours).at(static_cast<std::size_t>(name)));
}

QColor themeColour(ThemeColour name)
{
    return themeColour(name, darkInUse);
}

void useDarkColours(bool dark)
{
    darkInUse = dark;
}

bool usesDarkColours()
{
    return darkInUse;
}

QPalette lightPalette()
{
    return makePalette(false);
}

QPalette darkPalette()
{
    return makePalette(true);
}

} // namespace chrono_disk_map
