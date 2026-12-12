#pragma once

#include "settings/settings_section.h"

// --- Version ------------------------------------------------------------
// section_general.h 1.0.31

// --- Version history ----------------------------------------------------
// v1.0.31: Initial release: the first section, still without groups (they come in roadmap steps 24 and 25)

namespace chrono_disk_map {

// General, the first section and the page shown when the window opens (application-requirements.md 3.2 item 1, 7)
class GeneralSection : public SettingsSection
{
    Q_OBJECT

public:
    explicit GeneralSection(const SettingsContext& context);

    void load() override {}
    void apply() override {}
    void showDefaults() override {}

private:
    const SettingsContext m_context;
};

SettingsSection* createGeneralSection(const SettingsContext& context);

} // namespace chrono_disk_map
