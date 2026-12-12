#pragma once

#include "settings/settings_section.h"
#include "ui/app_settings.h"

// --- Version ------------------------------------------------------------
// section_styles.h 1.0.31

// --- Version history ----------------------------------------------------
// v1.0.31: Initial release: the map's colours as one page of three groups (SPECIFICATION.md 14.5, the owner, Q49)

class QComboBox;
class QLineEdit;
class QListWidget;
class QPushButton;
class QToolButton;

namespace chrono_disk_map {

// The colours of the map, which belong to Chrono Disk Map alone: "Default view style", "Flat colors" and
// "File classes"
class StylesSection : public SettingsSection
{
    Q_OBJECT

public:
    explicit StylesSection(const SettingsContext& context);

    void load() override;
    void apply() override {}
    void showDefaults() override;
    void store() override;
    // The colours and classes are no plain fields: compared with what was saved last
    bool hasChanges() const override;

private:
    void showValues(const AppSettings& values);
    QPushButton* makeSwatch(const char* objectName);
    void chooseColour(QPushButton* swatch);
    void showClasses(int select);
    void showSelectedClass();
    void changeSelectedClass();
    // A colour or a class changed: shown at once, as a field's change is
    void colourChanged();
    // The swatches and the class list again in the theme in use (P1, the owner, Q52)
    void repaintSwatches();

    const SettingsContext m_context;
    QComboBox* m_defaultStyle = nullptr;
    QList<std::pair<QPushButton*, QColor AppSettings::*>> m_flatSwatches;
    QListWidget* m_classes = nullptr;
    QToolButton* m_remove = nullptr;
    QLineEdit* m_classDescription = nullptr;
    QLineEdit* m_classExtensions = nullptr;
    QPushButton* m_classColour = nullptr;
    QList<FileClass> m_fileClasses;
    bool m_showingClass = false;
};

SettingsSection* createStylesSection(const SettingsContext& context);

} // namespace chrono_disk_map
