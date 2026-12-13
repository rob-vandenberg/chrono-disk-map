#pragma once

#include "settings/settings_section.h"
#include "settings/theme.h"

#include <QString>

// --- Version ------------------------------------------------------------
// section_general.h 2.0.48

// --- Version history ----------------------------------------------------
// v2.0.48: Whether Check Now was clicked in this window
// v2.0.47: The 13 languages, the one in use at the top, and the language in use when Settings opened
// v1.0.33: Check for updates and Factory reset (application-requirements.md 11.1 and 12.1)
// v1.0.32: Language, Theme and UI scaling (application-requirements.md 3.5.1, 8, 9 and 10)
// v1.0.31: Initial release: the first section, still without groups (they come in roadmap steps 24 and 25)

class QComboBox;
class QLabel;
class QPushButton;
class QRadioButton;
class QSlider;

namespace chrono_disk_map {

// General, the first section and the page shown when the window opens (application-requirements.md 3.2 item 1, 7):
// Language, Theme and UI scaling, each shown at once (Cancel puts back what was saved last), Check for updates and
// Factory reset
class GeneralSection : public SettingsSection
{
    Q_OBJECT

public:
    explicit GeneralSection(const SettingsContext& context);

    void load() override;
    void apply() override;
    void showDefaults() override;
    void revert() override;

signals:
    // Delete All Settings was confirmed: every settings file goes and the program starts again (section 12)
    void factoryResetRequested();

private:
    void askFactoryReset();
    // The Check for updates dropdown 30% wider than its longest item needs (section 11.1 item 2)
    void fitUpdates();
    // Check Now's answer beside it; Check Now greyed while a check runs (section 11.1 item 5)
    void showUpdateAnswer();
    void showTheme(Theme theme);
    // The 13 languages, the one in use when Settings opened at the top (application-requirements.md 8.1)
    void showLanguages();
    // The percentage beside the slider, and the scale in use once the slider is let go
    void showScale();

    const SettingsContext m_context;
    QComboBox* m_language;
    QRadioButton* m_light;
    QRadioButton* m_dark;
    QRadioButton* m_system;
    QSlider* m_scale;
    QLabel* m_scaleText;
    QComboBox* m_updates;
    QPushButton* m_checkNow;
    QLabel* m_updateAnswer;
    Theme m_themeBefore = Theme::System;
    int m_scaleBefore = 100;
    QString m_languageBefore;
    bool m_asked = false;  // Check Now was clicked in this window: only then its answer stands beside it
};

SettingsSection* createGeneralSection(const SettingsContext& context);

} // namespace chrono_disk_map
