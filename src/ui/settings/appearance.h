#pragma once

#include "settings/theme.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <optional>

// --- Version ------------------------------------------------------------
// appearance.h 2.0.47

// --- Version history ----------------------------------------------------
// v2.0.47: The 13 languages, the computer's language at the first start, the language shown at once and saved
//          like the theme; the Japanese font when the computer has none (application-requirements.md 8)
// v1.0.32: saveTheme and saveScale, each on its own, for Settings > General
// v1.0.30: The UI scaling, stored as appearance/scale
// v1.0.28: Initial release: the theme part of Chrono IP Scanner's Appearance (application-requirements.md 9);
//          the scale and the language follow in roadmap steps 22 and 24

class QFont;
class QSettings;

namespace chrono_disk_map {

// The theme, the scale and the language the program is shown in. What is chosen is shown at once, and kept only when it is saved.
class Appearance : public QObject
{
    Q_OBJECT

public:
    // Puts the stored theme in use, and follows the system's theme while that is chosen. A theme asked for (--dark,
    // --light) is shown instead of the stored one; it is stored only when the settings are saved.
    explicit Appearance(QSettings& settings, std::optional<Theme> asked = std::nullopt, QObject* parent = nullptr);

    Theme theme() const { return m_theme; }
    void setTheme(Theme theme);
    // The UI scaling, a whole percentage from 50 to 200 in steps of 5 (application-requirements.md 10)
    int scale() const;
    void setScale(int percent);
    void save();
    // Each on its own: Settings stores only what the person changed, so that a theme asked with --dark or --light
    // for one run is never stored by an OK that did not touch it
    void saveTheme();
    void saveScale();

    // The language in use, a code such as en_US, nl or pt_PT (application-requirements.md 8.3 item 7)
    QString language() const { return m_language; }
    // Shown at once, in every open window; kept only when it is saved
    void setLanguage(const QString& code);
    void saveLanguage();

    struct Language
    {
        QString code;
        QString name;  // in the language itself, never translated (8.1)
    };
    // The 13 languages the program has, in the order of their own names (application-requirements.md 8.2 item 4)
    static QList<Language> languages();
    // The language of a first start: the computer's (a QLocale name such as nl_BE) when the program has it, else
    // US English (8.1 item 8)
    static QString defaultLanguage(const QString& computer);

signals:
    // The colours or the theme changed; what keeps colours of its own makes them again.
    void themeChanged();
    void scaleChanged();

private:
    void showTheme();

    QSettings& m_settings;
    Theme m_theme = Theme::System;
    QString m_language;
};

inline constexpr const char* darkOption = "--dark";
inline constexpr const char* lightOption = "--light";

// The theme of this run from the program's own arguments (application-requirements.md 9.3.8); the last one wins.
std::optional<Theme> themeAsked(const QStringList& arguments);
// The arguments without --dark and --light, for the program's commands (SPECIFICATION.md 15.4).
QStringList withoutThemeOptions(QStringList arguments);

// Noto Sans 10pt as the program's font, from the program's own copies, never the desktop's font or size
// (application-requirements.md 14). A computer without a Japanese font gets the Noto Sans JP beside the program for
// the characters Noto Sans lacks (8.3 item 8).
void useProgramFont();
// Noto Sans Mono, the font of every monospaced text, at the program's size.
QFont monospacedFont();

} // namespace chrono_disk_map
