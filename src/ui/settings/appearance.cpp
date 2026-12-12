#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "settings/scaled_style.h"

#include <QApplication>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QPalette>
#include <QSettings>
#include <QStyleFactory>
#include <QStyleHints>

// --- Version ------------------------------------------------------------
// appearance.cpp 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: saveTheme and saveScale, each on its own, for Settings > General
// v1.0.30: The UI scaling: read at the start, shown at once, stored as appearance/scale
// v1.0.28: Initial release: the theme part of Chrono IP Scanner's Appearance (application-requirements.md 9),
//          --dark and --light, Noto Sans 10pt and Noto Sans Mono

namespace chrono_disk_map {

namespace {

// The group "appearance", never "general": Qt writes that one as [%General] and reads it back as "General", so the
// program would never find its own values (application-requirements.md 8.5 item 5).
const QString themeKey = QStringLiteral("appearance/theme");
const QString scaleKey = QStringLiteral("appearance/scale");
constexpr int standardScale = 100;
constexpr double programPoints = 10.0;

} // namespace

Appearance::Appearance(QSettings& settings, std::optional<Theme> asked, QObject* parent)
    : QObject(parent)
    , m_settings(settings)
    , m_theme(asked.value_or(themeFromName(settings.value(themeKey).toString())))
{
    // Fusion always, never the platform's own style, with the program's style on top (9.3.1)
    if (qobject_cast<ScaledStyle*>(QApplication::style()) == nullptr)
        QApplication::setStyle(new ScaledStyle(QStyleFactory::create(QStringLiteral("Fusion"))));
    // A stored value that is not a number gives the standard size, never the smallest (10.5 item 10)
    bool isNumber = false;
    const int scale = settings.value(scaleKey, standardScale).toInt(&isNumber);
    setProgramScale(isNumber ? scale : standardScale);
    showTheme();
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (m_theme == Theme::System)
            showTheme();
    });
}

void Appearance::showTheme()
{
    const bool dark = isDark(m_theme);
    // The named colours answer from this theme from now on; the icons follow it (toolbarIcon)
    useDarkColours(dark);
    const QPalette palette = dark ? darkPalette() : lightPalette();
    QApplication::setPalette(palette);
    // Every menu and every dropdown list has menu_base, in both themes (9.3.6)
    QPalette menus = palette;
    for (const QPalette::ColorRole role : {QPalette::Window, QPalette::Base, QPalette::Button})
        menus.setColor(role, themeColour(ThemeColour::MenuBase));
    for (const char* kind : {"QMenu", "QComboBoxPrivateContainer", "QComboBoxListView"})
        QApplication::setPalette(menus, kind);
    emit themeChanged();
}

void Appearance::setTheme(Theme theme)
{
    if (theme != m_theme) {
        m_theme = theme;
        showTheme();
    }
}

int Appearance::scale() const
{
    return programScale();
}

void Appearance::setScale(int percent)
{
    if (validProgramScale(percent) != programScale()) {
        setProgramScale(percent);
        emit scaleChanged();
    }
}

void Appearance::save()
{
    saveTheme();
    saveScale();
}

void Appearance::saveTheme()
{
    m_settings.setValue(themeKey, themeName(m_theme));
}

void Appearance::saveScale()
{
    m_settings.setValue(scaleKey, scale());
}

std::optional<Theme> themeAsked(const QStringList& arguments)
{
    std::optional<Theme> asked;
    for (const QString& each : arguments) {
        if (each == QLatin1String(darkOption))
            asked = Theme::Dark;
        else if (each == QLatin1String(lightOption))
            asked = Theme::Light;
    }
    return asked;
}

QStringList withoutThemeOptions(QStringList arguments)
{
    arguments.removeAll(QLatin1String(darkOption));
    arguments.removeAll(QLatin1String(lightOption));
    return arguments;
}

void useProgramFont()
{
    for (const char* file : {":/fonts/NotoSans-Regular.ttf", ":/fonts/NotoSans-Bold.ttf",
                             ":/fonts/NotoSansMono-Regular.ttf"})
        QFontDatabase::addApplicationFont(QLatin1String(file));
    QFont font = QApplication::font();
    font.setFamily(QStringLiteral("Noto Sans"));
    font.setPointSizeF(programPoints);
    QApplication::setFont(font);
}

QFont monospacedFont()
{
    // 10pt at 100%, in the scale in use, exact at every step of 5% (10.5 item 5)
    QFont font(QStringLiteral("Noto Sans Mono"));
    font.setStyleHint(QFont::Monospace);
    font.setPointSizeF(programPoints);
    return scaledFont(font);
}

} // namespace chrono_disk_map
