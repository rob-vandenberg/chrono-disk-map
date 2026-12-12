#include "settings/section_general.h"

#include "language_switch.h"
#include "settings/appearance.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QRadioButton>
#include <QSettings>
#include <QSlider>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// section_general.cpp 1.0.32

// --- Version history ----------------------------------------------------
// v1.0.32: Language, Theme and UI scaling (application-requirements.md 3.5.1, 8, 9 and 10), from Chrono IP Scanner's
//          General section without its update check, factory reset and table colours
// v1.0.31: Initial release: the first section, still without groups (they come in roadmap steps 24 and 25)

namespace chrono_disk_map {

namespace {

constexpr int marksEvery = 25;
constexpr int languageRows = 20;
constexpr int standardScale = 100;
constexpr QLatin1StringView languageKey("appearance/language");
// The languages the program ships: US English only for now (the owner, Q48); each in its own words
constexpr QLatin1StringView usEnglish("en_US");

} // namespace

GeneralSection::GeneralSection(const SettingsContext& context)
    : m_context(context)
    , m_language(new QComboBox)
    , m_light(new QRadioButton)
    , m_dark(new QRadioButton)
    , m_system(new QRadioButton)
    , m_scale(new QSlider(Qt::Horizontal))
    , m_scaleText(new QLabel)
{
    // Each heading in the language in use, also after it changes
    const auto heading = [this](const char* text) {
        QLabel* label = addHeading({});
        showTranslated(label, [label, text] { label->setText(tr(text)); });
    };
    heading(QT_TR_NOOP("Language"));
    m_language->setObjectName(QStringLiteral("language"));
    // 20 languages before a scroll bar (section 8.1 item 4); a language's name is never translated
    m_language->setMaxVisibleItems(languageRows);
    m_language->addItem(QStringLiteral("English (United States)"), QString(usEnglish));
    m_language->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    auto* languageRow = new QHBoxLayout;
    languageRow->addWidget(m_language);
    languageRow->addStretch(1);
    rows()->addLayout(languageRow);
    addSeparator();

    heading(QT_TR_NOOP("Theme"));
    m_light->setObjectName(QStringLiteral("themeLight"));
    m_dark->setObjectName(QStringLiteral("themeDark"));
    m_system->setObjectName(QStringLiteral("themeSystem"));
    for (QRadioButton* button : {m_light, m_dark, m_system})
        rows()->addWidget(button);
    addSeparator();

    heading(QT_TR_NOOP("UI scaling"));
    m_scale->setObjectName(QStringLiteral("scale"));
    m_scale->setRange(smallestProgramScale, largestProgramScale);
    m_scale->setTickInterval(marksEvery);
    m_scale->setTickPosition(QSlider::TicksAbove);
    m_scale->setSingleStep(programScaleStep);
    // Page Up and Page Down move one step of 5% too (section 10.2 item 7)
    m_scale->setPageStep(programScaleStep);
    auto* scaleRow = new QHBoxLayout;
    scaleRow->addWidget(m_scale, 1);
    scaleRow->addWidget(m_scaleText);
    rows()->addLayout(scaleRow);
    addSeparator();

    showTranslated(this, [this] {
        m_light->setText(tr("Light"));
        m_dark->setText(tr("Dark"));
        m_system->setText(tr("Follow the system"));
        m_scaleText->setText(tr("%1%").arg(m_scale->value()));
    });

    // Shown at once; Cancel puts back the one saved last (section 5.2)
    connect(m_light, &QRadioButton::clicked, this, [this] { m_context.appearance.setTheme(Theme::Light); });
    connect(m_dark, &QRadioButton::clicked, this, [this] { m_context.appearance.setTheme(Theme::Dark); });
    connect(m_system, &QRadioButton::clicked, this, [this] { m_context.appearance.setTheme(Theme::System); });
    connect(m_scale, &QSlider::valueChanged, this, &GeneralSection::showScale);
    // While it is dragged nothing is scaled: the slider would move away from under the pointer (section 10.2)
    connect(m_scale, &QSlider::sliderReleased, this, [this] { m_context.appearance.setScale(m_scale->value()); });
}

void GeneralSection::showScale()
{
    if (const int valid = validProgramScale(m_scale->value()); valid != m_scale->value()) {
        m_scale->setValue(valid);
        return;
    }
    m_scaleText->setText(tr("%1%").arg(m_scale->value()));
    if (!m_scale->isSliderDown())
        m_context.appearance.setScale(m_scale->value());
}

void GeneralSection::showTheme(Theme theme)
{
    (theme == Theme::Light ? m_light : theme == Theme::Dark ? m_dark : m_system)->setChecked(true);
    m_context.appearance.setTheme(theme);
}

void GeneralSection::load()
{
    m_themeBefore = m_context.appearance.theme();
    m_scaleBefore = m_context.appearance.scale();
    m_language->setCurrentIndex(qMax(0, m_language->findData(m_context.settings.value(languageKey, QString(usEnglish)))));
    showTheme(m_themeBefore);
    m_scale->setValue(m_scaleBefore);
    showScale();
}

void GeneralSection::apply()
{
    m_context.settings.setValue(languageKey, m_language->currentData());
    // Only what changed: a theme asked with --dark or --light for this run is not stored by an OK that left it alone
    if (m_context.appearance.theme() != m_themeBefore)
        m_context.appearance.saveTheme();
    if (m_context.appearance.scale() != m_scaleBefore)
        m_context.appearance.saveScale();
    // Settings may stay open (Apply): Cancel then puts back what is saved now
    m_themeBefore = m_context.appearance.theme();
    m_scaleBefore = m_context.appearance.scale();
}

void GeneralSection::showDefaults()
{
    m_language->setCurrentIndex(qMax(0, m_language->findData(QString(usEnglish))));
    showTheme(Theme::System);
    m_scale->setValue(standardScale);
}

void GeneralSection::revert()
{
    m_context.appearance.setTheme(m_themeBefore);
    m_context.appearance.setScale(m_scaleBefore);
}

SettingsSection* createGeneralSection(const SettingsContext& context)
{
    return new GeneralSection(context);
}

} // namespace chrono_disk_map
