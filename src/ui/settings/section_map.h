#pragma once

#include "settings/settings_section.h"
#include "ui/app_settings.h"

#include <QList>

#include <variant>

// --- Version ------------------------------------------------------------
// section_map.h 1.0.31

// --- Version history ----------------------------------------------------
// v1.0.31: Initial release: Geometry, Animation, Behavior and Look as groups in frames (SPECIFICATION.md 14.1 to 14.4)

class QCheckBox;
class QLabel;
class QSlider;

namespace chrono_disk_map {

// A slider with a word at each end: "Small" ... "Big"
struct MapSlider
{
    const char* objectName;
    int AppSettings::*field;
    const char* low;   // QT_TRANSLATE_NOOP("MapSection", ...)
    const char* high;  // QT_TRANSLATE_NOOP("MapSection", ...)
    int minimum = 0;
    int maximum = 100;
};

// A tick box
struct MapCheck
{
    const char* objectName;
    bool AppSettings::*field;
    const char* text;  // QT_TRANSLATE_NOOP("MapSection", ...)
};

// One group: a heading with a frame, and its controls one under another (application-requirements.md 4)
struct MapGroup
{
    const char* heading;  // QT_TRANSLATE_NOOP("MapSection", ...)
    QList<std::variant<MapSlider, MapCheck>> controls;
};

// A section of the map's settings that are sliders and tick boxes: every change is shown at once (store)
class MapSection : public SettingsSection
{
    Q_OBJECT

public:
    MapSection(const SettingsContext& context, const QList<MapGroup>& groups);

    void load() override;
    void apply() override {}
    void showDefaults() override;
    void store() override;

private:
    // Puts these settings' values into the fields
    void showValues(const AppSettings& values);

    const SettingsContext m_context;
    QList<MapGroup> m_groups;
    QList<std::pair<QSlider*, int AppSettings::*>> m_sliders;
    QList<std::pair<QCheckBox*, bool AppSettings::*>> m_checks;
};

// The four sections, as SPECIFICATION.md chapter 14 groups them
SettingsSection* createGeometrySection(const SettingsContext& context);
SettingsSection* createAnimationSection(const SettingsContext& context);
SettingsSection* createBehaviorSection(const SettingsContext& context);
SettingsSection* createLookSection(const SettingsContext& context);

} // namespace chrono_disk_map
