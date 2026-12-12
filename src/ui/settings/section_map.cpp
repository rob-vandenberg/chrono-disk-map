#include "settings/section_map.h"

#include "language_switch.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QSlider>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// section_map.cpp 1.0.31

// --- Version history ----------------------------------------------------
// v1.0.31: Initial release: Geometry, Animation, Behavior and Look as groups in frames (SPECIFICATION.md 14.1 to 14.4)

namespace chrono_disk_map {

namespace {

QString translated(const char* text)
{
    return QCoreApplication::translate("MapSection", text);
}

} // namespace

MapSection::MapSection(const SettingsContext& context, const QList<MapGroup>& groups)
    : m_context(context)
    , m_groups(groups)
{
    QList<std::pair<QLabel*, const char*>> words;  // every word of the page, for the language in use
    for (const MapGroup& group : m_groups) {
        words.append({addHeading(QString()), group.heading});
        for (const auto& control : group.controls) {
            if (const auto* slider = std::get_if<MapSlider>(&control)) {
                // The slider takes the whole width of the frame, its two words at its ends (4 item 4)
                auto* field = new QSlider(Qt::Horizontal);
                field->setObjectName(QLatin1String(slider->objectName));
                field->setRange(slider->minimum, slider->maximum);
                field->setTracking(false);  // takes effect when the mouse button is released (5.2 item 1)
                auto* low = new QLabel;
                auto* high = new QLabel;
                auto* row = new QHBoxLayout;
                row->addWidget(low);
                row->addWidget(field, 1);
                row->addWidget(high);
                rows()->addLayout(row);
                words.append({low, slider->low});
                words.append({high, slider->high});
                m_sliders.append({field, slider->field});
            } else {
                const auto& check = std::get<MapCheck>(control);
                auto* field = new QCheckBox;
                field->setObjectName(QLatin1String(check.objectName));
                rows()->addWidget(field);
                m_checks.append({field, check.field});
            }
        }
        addSeparator();
    }
    showTranslated(this, [this, words] {
        for (const auto& [label, text] : words)
            label->setText(translated(text));
        qsizetype check = 0;
        for (const MapGroup& group : std::as_const(m_groups))
            for (const auto& control : group.controls)
                if (const auto* each = std::get_if<MapCheck>(&control))
                    m_checks.at(check++).first->setText(translated(each->text));
    });
}

void MapSection::showValues(const AppSettings& values)
{
    for (const auto& [slider, field] : std::as_const(m_sliders))
        slider->setValue(values.*field);
    for (const auto& [check, field] : std::as_const(m_checks))
        check->setChecked(values.*field);
}

void MapSection::load()
{
    showValues(m_context.map);
}

void MapSection::showDefaults()
{
    // The standard values of this section only; the other sections keep theirs (5.3 item 1)
    showValues(AppSettings());
}

void MapSection::store()
{
    for (const auto& [slider, field] : std::as_const(m_sliders))
        m_context.map.*field = slider->value();
    for (const auto& [check, field] : std::as_const(m_checks))
        m_context.map.*field = check->isChecked();
}

SettingsSection* createGeometrySection(const SettingsContext& context)
{
    return new MapSection(context, {
        {QT_TRANSLATE_NOOP("MapSection", "Element font size"),
         {MapSlider{"elementFontSize", &AppSettings::elementFontSize, QT_TRANSLATE_NOOP("MapSection", "Small"),
                    QT_TRANSLATE_NOOP("MapSection", "Big")}}},
        {QT_TRANSLATE_NOOP("MapSection", "Minimum element size (pixel)"),
         {MapSlider{"minimumElementSize", &AppSettings::minimumElementSize, QT_TRANSLATE_NOOP("MapSection", "Small"),
                    QT_TRANSLATE_NOOP("MapSection", "Big")}}},
        {QT_TRANSLATE_NOOP("MapSection", "Element proportions"),
         {MapSlider{"elementProportions", &AppSettings::elementProportions, QT_TRANSLATE_NOOP("MapSection", "Tall"),
                    QT_TRANSLATE_NOOP("MapSection", "Wide")}}},
        {QT_TRANSLATE_NOOP("MapSection", "Initial detail level"),
         {MapSlider{"initialDetailLevel", &AppSettings::initialDetailLevel, "1", "15", 1, 15}}},
        {QT_TRANSLATE_NOOP("MapSection", "Map"),
         {MapCheck{"showFreeSpaceOnNewViews", &AppSettings::showFreeSpaceOnNewViews,
                   QT_TRANSLATE_NOOP("MapSection", "Show free space on new views")},
          MapCheck{"showUnknownSpaceOnNewViews", &AppSettings::showUnknownSpaceOnNewViews,
                   QT_TRANSLATE_NOOP("MapSection", "Show unknown space on new views")},
          MapCheck{"sortItems", &AppSettings::sortItems, QT_TRANSLATE_NOOP("MapSection", "Sort items")}}},
    });
}

SettingsSection* createAnimationSection(const SettingsContext& context)
{
    return new MapSection(context, {
        {QT_TRANSLATE_NOOP("MapSection", "Zoom animation duration"),
         {MapSlider{"zoomAnimationDuration", &AppSettings::zoomAnimationDuration,
                    QT_TRANSLATE_NOOP("MapSection", "Fast"), QT_TRANSLATE_NOOP("MapSection", "Slow")},
          MapCheck{"dynaZoom", &AppSettings::dynaZoom,
                   QT_TRANSLATE_NOOP("MapSection", "DynaZoom (elements do arrange during zoom)")}}},
        {QT_TRANSLATE_NOOP("MapSection", "Animation smoothness (framerate)"),
         {MapSlider{"animationSmoothness", &AppSettings::animationSmoothness,
                    QT_TRANSLATE_NOOP("MapSection", "Smooth"), QT_TRANSLATE_NOOP("MapSection", "Jerky")},
          MapCheck{"dynaSmooth", &AppSettings::dynaSmooth,
                   QT_TRANSLATE_NOOP("MapSection", "DynaSmooth (framerate depends on user interaction)")}}},
    });
}

SettingsSection* createBehaviorSection(const SettingsContext& context)
{
    return new MapSection(context, {
        {QT_TRANSLATE_NOOP("MapSection", "File system"),
         {MapCheck{"changesDetection", &AppSettings::changesDetection,
                   QT_TRANSLATE_NOOP("MapSection", "File system changes detection")}}},
        {QT_TRANSLATE_NOOP("MapSection", "Main window"),
         {MapCheck{"flashWindowAfterScan", &AppSettings::flashWindowAfterScan,
                   QT_TRANSLATE_NOOP("MapSection", "Flash window after scan if hidden")}}},
        {QT_TRANSLATE_NOOP("MapSection", "Element tooltip"),
         {MapCheck{"tooltipKeepOpen", &AppSettings::tooltipKeepOpen, QT_TRANSLATE_NOOP("MapSection", "Keep open on change")},
          MapCheck{"tooltipDateAndTime", &AppSettings::tooltipDateAndTime,
                   QT_TRANSLATE_NOOP("MapSection", "Show file date and time")},
          MapCheck{"tooltipAge", &AppSettings::tooltipAge, QT_TRANSLATE_NOOP("MapSection", "Show file age")}}},
        {QT_TRANSLATE_NOOP("MapSection", "Log"),
         {MapCheck{"logScanWarnings", &AppSettings::logScanWarnings, QT_TRANSLATE_NOOP("MapSection", "Log scan warnings")}}},
    });
}

SettingsSection* createLookSection(const SettingsContext& context)
{
    return new MapSection(context, {
        {QT_TRANSLATE_NOOP("MapSection", "Level contrast"),
         {MapSlider{"levelContrast", &AppSettings::levelContrast, QT_TRANSLATE_NOOP("MapSection", "Flat"),
                    QT_TRANSLATE_NOOP("MapSection", "Deep")}}},
        {QT_TRANSLATE_NOOP("MapSection", "Border contrast"),
         {MapSlider{"borderContrast", &AppSettings::borderContrast, QT_TRANSLATE_NOOP("MapSection", "Smooth"),
                    QT_TRANSLATE_NOOP("MapSection", "Hard")}}},
        {QT_TRANSLATE_NOOP("MapSection", "Hilight halo levels"),
         {MapSlider{"haloLevels", &AppSettings::haloLevels, QT_TRANSLATE_NOOP("MapSection", "Quiet"),
                    QT_TRANSLATE_NOOP("MapSection", "Psychedelic")}}},
        {QT_TRANSLATE_NOOP("MapSection", "Effects"),
         {MapCheck{"mouseHover", &AppSettings::mouseHover, QT_TRANSLATE_NOOP("MapSection", "Mouse hover")},
          MapCheck{"dropShadow", &AppSettings::dropShadow, QT_TRANSLATE_NOOP("MapSection", "Drop shadow")}}},
    });
}

} // namespace chrono_disk_map
