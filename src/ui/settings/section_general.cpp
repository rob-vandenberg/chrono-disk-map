#include "settings/section_general.h"

// --- Version ------------------------------------------------------------
// section_general.cpp 1.0.31

// --- Version history ----------------------------------------------------
// v1.0.31: Initial release: the first section, still without groups (they come in roadmap steps 24 and 25)

namespace chrono_disk_map {

GeneralSection::GeneralSection(const SettingsContext& context)
    : m_context(context)
{
}

SettingsSection* createGeneralSection(const SettingsContext& context)
{
    return new GeneralSection(context);
}

} // namespace chrono_disk_map
