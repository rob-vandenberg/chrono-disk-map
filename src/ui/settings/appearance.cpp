#include "settings/appearance.h"
#include "language_switch.h"
#include "settings/program_scale.h"
#include "settings/scaled_style.h"

#include <QApplication>
#include <QDir>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QLocale>
#include <QPalette>
#include <QSettings>
#include <QStyleFactory>
#include <QStyleHints>

#include <algorithm>

// --- Version ------------------------------------------------------------
// appearance.cpp 2.0.47

// --- Version history ----------------------------------------------------
// v2.0.47: The 13 languages; the computer's language at the first start, kept from then on; a stored language the
//          program does not have shows US English; Noto Sans JP when the computer has no Japanese font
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
const QString languageKey = QStringLiteral("appearance/language");
const QString usEnglish = QStringLiteral("en_US");
constexpr int standardScale = 100;
constexpr double programPoints = 10.0;

} // namespace

Appearance::Appearance(QSettings& settings, std::optional<Theme> asked, QObject* parent)
    : QObject(parent)
    , m_settings(settings)
    , m_theme(asked.value_or(themeFromName(settings.value(themeKey).toString())))
{
    // The first start of each person chooses the language once, the computer's when the program has it; it is kept
    // from then on (application-requirements.md 8.1 item 8). A stored language the program does not have shows US
    // English (8.3 item 7).
    if (!settings.contains(languageKey))
        settings.setValue(languageKey, defaultLanguage(QLocale::system().name()));
    const QString stored = settings.value(languageKey).toString();
    const QList<Language> known = languages();
    const bool isKnown = std::any_of(known.cbegin(), known.cend(), [&stored](const Language& each) {
        return each.code == stored;
    });
    m_language = isKnown ? stored : usEnglish;
    showLanguage(m_language);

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

void Appearance::setLanguage(const QString& code)
{
    m_language = code;
    showLanguage(code);
}

void Appearance::saveLanguage()
{
    m_settings.setValue(languageKey, m_language);
}

QList<Appearance::Language> Appearance::languages()
{
    // Each named in its own language, so a person finds their own whatever language is in use (8.1)
    return {
        {QStringLiteral("da"), QStringLiteral("Dansk")},
        {QStringLiteral("de"), QStringLiteral("Deutsch")},
        {QStringLiteral("en_GB"), QStringLiteral("English (United Kingdom)")},
        {QStringLiteral("en_US"), QStringLiteral("English (United States)")},
        {QStringLiteral("es"), QStringLiteral("Español")},
        {QStringLiteral("fr"), QStringLiteral("Français")},
        {QStringLiteral("it"), QStringLiteral("Italiano")},
        {QStringLiteral("nl"), QStringLiteral("Nederlands")},
        {QStringLiteral("nb"), QStringLiteral("Norsk bokmål")},
        {QStringLiteral("pt_PT"), QStringLiteral("Português (Portugal)")},
        {QStringLiteral("fi"), QStringLiteral("Suomi")},
        {QStringLiteral("sv"), QStringLiteral("Svenska")},
        {QStringLiteral("ja"), QStringLiteral("日本語")},
    };
}

QString Appearance::defaultLanguage(const QString& computer)
{
    const QList<Language> known = languages();
    const auto has = [&known](const QString& code) {
        return std::any_of(known.cbegin(), known.cend(), [&code](const Language& each) { return each.code == code; });
    };
    // The language with its country first (en_GB, pt_PT), then the language alone (nl_BE gives nl)
    if (has(computer))
        return computer;
    const QString alone = computer.section(QLatin1Char('_'), 0, 0);
    // English and Portuguese go by their country: another English is US English, Brazilian is not pt_PT
    if (alone != QLatin1String("en") && alone != QLatin1String("pt") && has(alone))
        return alone;
    // Norwegian without its written form is Bokmål
    if (alone == QLatin1String("no"))
        return QStringLiteral("nb");
    return usEnglish;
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
    // Japanese needs a font with its characters: a computer without one gets the Noto Sans JP beside the program, for
    // this program only; nothing is installed into the system (8.3 item 8)
    if (QFontDatabase::families(QFontDatabase::Japanese).isEmpty()) {
        const QDir fonts(QDir(QApplication::applicationDirPath()).filePath(QStringLiteral("fonts")));
        QString japanese;
        for (const char* file : {"NotoSansJP-Regular.otf", "NotoSansJP-Bold.otf"}) {
            const int id = QFontDatabase::addApplicationFont(fonts.filePath(QLatin1String(file)));
            if (id >= 0 && japanese.isEmpty() && !QFontDatabase::applicationFontFamilies(id).isEmpty())
                japanese = QFontDatabase::applicationFontFamilies(id).constFirst();
        }
        if (!japanese.isEmpty())
            font.setFamilies({QStringLiteral("Noto Sans"), japanese});
    }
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
