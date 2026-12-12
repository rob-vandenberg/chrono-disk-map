#pragma once

#include "settings/theme.h"

#include <QObject>
#include <QStringList>

#include <optional>

// --- Version ------------------------------------------------------------
// appearance.h 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: saveTheme and saveScale, each on its own, for Settings > General
// v1.0.30: The UI scaling, stored as appearance/scale
// v1.0.28: Initial release: the theme part of Chrono IP Scanner's Appearance (application-requirements.md 9);
//          the scale and the language follow in roadmap steps 22 and 24

class QFont;
class QSettings;

namespace chrono_disk_map {

// The theme and the scale the program is shown in. What is chosen is shown at once, and kept only when it is saved.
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

signals:
    // The colours or the theme changed; what keeps colours of its own makes them again.
    void themeChanged();
    void scaleChanged();

private:
    void showTheme();

    QSettings& m_settings;
    Theme m_theme = Theme::System;
};

inline constexpr const char* darkOption = "--dark";
inline constexpr const char* lightOption = "--light";

// The theme of this run from the program's own arguments (application-requirements.md 9.3.8); the last one wins.
std::optional<Theme> themeAsked(const QStringList& arguments);
// The arguments without --dark and --light, for the program's commands (SPECIFICATION.md 15.4).
QStringList withoutThemeOptions(QStringList arguments);

// Noto Sans 10pt as the program's font, from the program's own copies, never the desktop's font or size
// (application-requirements.md 14).
void useProgramFont();
// Noto Sans Mono, the font of every monospaced text, at the program's size.
QFont monospacedFont();

} // namespace chrono_disk_map
