#pragma once

#include "settings/settings_section.h"
#include "settings/theme.h"

// --- Version ------------------------------------------------------------
// section_general.h 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: Language, Theme and UI scaling (application-requirements.md 3.5.1, 8, 9 and 10)
// v1.0.31: Initial release: the first section, still without groups (they come in roadmap steps 24 and 25)

class QComboBox;
class QLabel;
class QRadioButton;
class QSlider;

namespace chrono_disk_map {

// General, the first section and the page shown when the window opens (application-requirements.md 3.2 item 1, 7):
// Language, Theme and UI scaling, each shown at once; Cancel puts back what was saved last
class GeneralSection : public SettingsSection
{
    Q_OBJECT

public:
    explicit GeneralSection(const SettingsContext& context);

    void load() override;
    void apply() override;
    void showDefaults() override;
    void revert() override;

private:
    void showTheme(Theme theme);
    // The percentage beside the slider, and the scale in use once the slider is let go
    void showScale();

    const SettingsContext m_context;
    QComboBox* m_language;
    QRadioButton* m_light;
    QRadioButton* m_dark;
    QRadioButton* m_system;
    QSlider* m_scale;
    QLabel* m_scaleText;
    Theme m_themeBefore = Theme::System;
    int m_scaleBefore = 100;
};

SettingsSection* createGeneralSection(const SettingsContext& context);

} // namespace chrono_disk_map
