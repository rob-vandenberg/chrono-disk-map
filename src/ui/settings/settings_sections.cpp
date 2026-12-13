#include "settings/settings_sections.h"

#include "settings/section_general.h"
#include "settings/section_map.h"
#include "settings/section_shortcuts.h"
#include "settings/section_styles.h"

#include <QCoreApplication>

// --- Version ------------------------------------------------------------
// settings_sections.cpp 1.0.43

// --- Version history ----------------------------------------------------
// v1.0.43: Keyboard shortcuts, the last section (19.1)
// v1.0.31: Initial release: the six sections of Chrono Disk Map's Settings window, in their order

namespace chrono_disk_map {

QList<SettingsSectionEntry> settingsSectionEntries()
{
    return {
        {settings_sections::general, QT_TRANSLATE_NOOP("SettingsSections", "General"), createGeneralSection},
        {settings_sections::geometry, QT_TRANSLATE_NOOP("SettingsSections", "Geometry"), createGeometrySection},
        {settings_sections::animation, QT_TRANSLATE_NOOP("SettingsSections", "Animation"), createAnimationSection},
        {settings_sections::behavior, QT_TRANSLATE_NOOP("SettingsSections", "Behavior"), createBehaviorSection},
        {settings_sections::look, QT_TRANSLATE_NOOP("SettingsSections", "Look"), createLookSection},
        {settings_sections::styles, QT_TRANSLATE_NOOP("SettingsSections", "Styles"), createStylesSection},
        {settings_sections::keyboardShortcuts, QT_TRANSLATE_NOOP("SettingsSections", "Keyboard shortcuts"),
         createShortcutsSection},
    };
}

} // namespace chrono_disk_map
