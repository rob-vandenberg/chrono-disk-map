#pragma once

#include "settings/settings_section.h"

#include <QList>
#include <QString>

#include <functional>

// --- Version ------------------------------------------------------------
// settings_sections.h 1.0.43

// --- Version history ----------------------------------------------------
// v1.0.43: Keyboard shortcuts, the last section (19.1)
// v1.0.31: Initial release: the six sections of Chrono Disk Map's Settings window, in their order

namespace chrono_disk_map {

// The sections by their page, never by their words (application-requirements.md 3.2 item 6)
namespace settings_sections {
inline const QString general = QStringLiteral("general");
inline const QString geometry = QStringLiteral("geometry");
inline const QString animation = QStringLiteral("animation");
inline const QString behavior = QStringLiteral("behavior");
inline const QString look = QStringLiteral("look");
inline const QString styles = QStringLiteral("styles");
inline const QString keyboardShortcuts = QStringLiteral("keyboard-shortcuts");
} // namespace settings_sections

struct SettingsSectionEntry
{
    QString id{};
    const char* caption = ""; // QT_TRANSLATE_NOOP("SettingsSections", ...)
    std::function<SettingsSection*(const SettingsContext& context)> create{};
};

// General first, then the five of the map, none nested (SPECIFICATION.md chapter 14, the owner, Q44), then Keyboard
// shortcuts (application-requirements.md 19.1)
QList<SettingsSectionEntry> settingsSectionEntries();

} // namespace chrono_disk_map
