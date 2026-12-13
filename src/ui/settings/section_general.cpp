#include "settings/section_general.h"

#include "language_switch.h"
#include "settings/appearance.h"
#include "settings/drawn_gap.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "updater.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include "ui/c_message_box.h"
#include <QPushButton>
#include <QRadioButton>
#include <QResizeEvent>
#include <QSettings>
#include <QSignalBlocker>
#include <QSlider>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// section_general.cpp 2.0.50

// --- Version history ----------------------------------------------------
// v2.0.50: Check Now's answer asks for the height it needs at its real width: no taller window, no scroll bar
// v2.0.48: Check Now's answer only after Check Now was clicked in this window (the owner)
// v2.0.47: The 13 languages, the one in use at the top; a choice is shown at once and Cancel puts the old one back;
//          Restore Defaults chooses the computer's language (application-requirements.md 8.1)
// v1.0.40: CMessageBox in place of QMessageBox (application-requirements.md 2.1)
// v1.0.38: 12 pixels from the UI scaling slider to its percentage, 6 between the Check for updates dropdown and
//          Check Now (application-requirements.md section 4, gaps E and F)
// v1.0.33: Check for updates (with Check Now) and Factory reset (Delete All Settings), as in Chrono IP Scanner
//          (application-requirements.md 11.1 and 12.1)
// v1.0.32: Language, Theme and UI scaling (application-requirements.md 3.5.1, 8, 9 and 10), from Chrono IP Scanner's
//          General section without its update check, factory reset and table colours
// v1.0.31: Initial release: the first section, still without groups (they come in roadmap steps 24 and 25)

namespace chrono_disk_map {

namespace {

constexpr int marksEvery = 25;
constexpr int languageRows = 20;
constexpr int standardScale = 100;
constexpr double updatesWider = 1.3;
constexpr int besideEachOther = 6;   // between controls beside each other (gap E)
constexpr int sliderToPercent = 12;  // from the UI scaling slider to its percentage (gap F)

// The answer of Check Now: it wraps when it is long, and asks for the height its text needs at the width it really
// has. Qt's own measure of a wrapping text guesses a narrower width, and takes its smallest height at its narrowest,
// one word on each line: General asked for more height than it needs, the window grew and its scroll bar showed.
class AnswerLabel : public QLabel
{
public:
    bool hasHeightForWidth() const override { return false; }
    QSize sizeHint() const override { return atRealWidth(QLabel::sizeHint()); }
    QSize minimumSizeHint() const override { return atRealWidth(QLabel::minimumSizeHint()); }

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        QLabel::resizeEvent(event);
        if (event->size().width() != event->oldSize().width()) {
            updateGeometry();
        }
    }

private:
    [[nodiscard]] QSize atRealWidth(QSize size) const
    {
        if (!text().isEmpty()) {
            size.setHeight(QLabel::heightForWidth(width()));
        }
        return size;
    }
};

} // namespace

GeneralSection::GeneralSection(const SettingsContext& context)
    : m_context(context)
    , m_language(new QComboBox)
    , m_light(new QRadioButton)
    , m_dark(new QRadioButton)
    , m_system(new QRadioButton)
    , m_scale(new QSlider(Qt::Horizontal))
    , m_scaleText(new QLabel)
    , m_updates(new QComboBox)
    , m_checkNow(new QPushButton)
    , m_updateAnswer(new AnswerLabel)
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
    // Filled by load(): the language in use first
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
    new DrawnGap(scaleRow, m_scale, m_scaleText, sliderToPercent);
    rows()->addLayout(scaleRow);
    addSeparator();

    // How often the program looks on GitHub by itself (section 11.1)
    heading(QT_TR_NOOP("Check for updates"));
    m_updates->setObjectName(QStringLiteral("updates"));
    m_checkNow->setObjectName(QStringLiteral("checkNow"));
    m_updateAnswer->setObjectName(QStringLiteral("updateAnswer"));
    m_updates->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    for (const CheckFrequency each : {CheckFrequency::Daily, CheckFrequency::Weekly, CheckFrequency::Monthly,
                                      CheckFrequency::Quarterly, CheckFrequency::Never})
        m_updates->addItem({}, static_cast<int>(each));
    // Check Now to the right of the dropdown, its answer to the right of it, wrapping when long (section 11.1)
    m_updateAnswer->setWordWrap(true);
    auto* updatesRow = new QHBoxLayout;
    updatesRow->addWidget(m_updates);
    updatesRow->addWidget(m_checkNow);
    new DrawnGap(updatesRow, m_updates, m_checkNow, besideEachOther);
    updatesRow->addWidget(m_updateAnswer, 1);
    rows()->addLayout(updatesRow);
    if (m_context.updater != nullptr) {
        // The answer stands only after a click here: a window opened again starts without the last one (the owner)
        connect(m_checkNow, &QPushButton::clicked, this, [this] { m_asked = true; });
        connect(m_checkNow, &QPushButton::clicked, m_context.updater, &Updater::checkNow);
        connect(m_context.updater, &Updater::stateChanged, this, &GeneralSection::showUpdateAnswer);
    }
    // Measured again at every scale, once the new font is in use
    whenScaled(m_updates, [this] { QMetaObject::invokeMethod(this, &GeneralSection::fitUpdates, Qt::QueuedConnection); });
    addSeparator();

    // Last in the section (section 12.1 item 1)
    heading(QT_TR_NOOP("Factory reset"));
    auto* erase = new QPushButton;
    erase->setObjectName(QStringLiteral("deleteAllSettings"));
    connect(erase, &QPushButton::clicked, this, &GeneralSection::askFactoryReset);
    auto* eraseRow = new QHBoxLayout;
    eraseRow->addWidget(erase);
    eraseRow->addStretch(1);
    rows()->addLayout(eraseRow);
    addSeparator();

    showTranslated(this, [this, erase] {
        erase->setText(tr("Delete All Settings"));
        m_checkNow->setText(tr("Check Now"));
        const QString frequencies[] = {tr("Daily"), tr("Weekly"), tr("Monthly"), tr("Quarterly"), tr("Never")};
        for (int index = 0; index < m_updates->count(); ++index)
            m_updates->setItemText(index, frequencies[index]);
        // Measured again when its words change: another language's are wider (section 11.1 item 2)
        fitUpdates();
        showUpdateAnswer();
        m_light->setText(tr("Light"));
        m_dark->setText(tr("Dark"));
        m_system->setText(tr("Follow the system"));
        m_scaleText->setText(tr("%1%").arg(m_scale->value()));
    });

    // Shown at once; Cancel puts back the one saved last (section 5.2)
    connect(m_light, &QRadioButton::clicked, this, [this] { m_context.appearance.setTheme(Theme::Light); });
    connect(m_dark, &QRadioButton::clicked, this, [this] { m_context.appearance.setTheme(Theme::Dark); });
    connect(m_system, &QRadioButton::clicked, this, [this] { m_context.appearance.setTheme(Theme::System); });
    connect(m_language, &QComboBox::currentIndexChanged, this,
            [this] { m_context.appearance.setLanguage(m_language->currentData().toString()); });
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

void GeneralSection::showLanguages()
{
    // The language in use when Settings opens stands at the top, then the others in the order of their own names
    // (section 8.1); the order stays while other languages are tried
    const QSignalBlocker quiet(m_language);
    m_language->clear();
    const QList<Appearance::Language> languages = Appearance::languages();
    for (const Appearance::Language& language : languages) {
        if (language.code == m_languageBefore)
            m_language->addItem(language.name, language.code);
    }
    for (const Appearance::Language& language : languages) {
        if (language.code != m_languageBefore)
            m_language->addItem(language.name, language.code);
    }
}

void GeneralSection::load()
{
    m_themeBefore = m_context.appearance.theme();
    m_scaleBefore = m_context.appearance.scale();
    m_languageBefore = m_context.appearance.language();
    showLanguages();
    {
        const QSignalBlocker quiet(m_language);
        m_language->setCurrentIndex(qMax(0, m_language->findData(m_languageBefore)));
    }
    showTheme(m_themeBefore);
    m_scale->setValue(m_scaleBefore);
    showScale();
    const int updates =
        m_context.settings.value(update_settings::frequency, static_cast<int>(update_settings::defaultFrequency)).toInt();
    m_updates->setCurrentIndex(qMax(0, m_updates->findData(updates)));
}

void GeneralSection::apply()
{
    m_context.appearance.setLanguage(m_language->currentData().toString());
    m_context.appearance.saveLanguage();
    m_context.settings.setValue(update_settings::frequency, m_updates->currentData().toInt());
    // Only what changed: a theme asked with --dark or --light for this run is not stored by an OK that left it alone
    if (m_context.appearance.theme() != m_themeBefore)
        m_context.appearance.saveTheme();
    if (m_context.appearance.scale() != m_scaleBefore)
        m_context.appearance.saveScale();
    // Settings may stay open (Apply): Cancel then puts back what is saved now
    m_themeBefore = m_context.appearance.theme();
    m_scaleBefore = m_context.appearance.scale();
    m_languageBefore = m_context.appearance.language();
}

void GeneralSection::showDefaults()
{
    // The computer's language when the program has it, else US English (section 8.1 item 8)
    m_language->setCurrentIndex(qMax(0, m_language->findData(Appearance::defaultLanguage(QLocale::system().name()))));
    showTheme(Theme::System);
    m_scale->setValue(standardScale);
    m_updates->setCurrentIndex(m_updates->findData(static_cast<int>(update_settings::defaultFrequency)));
}

void GeneralSection::askFactoryReset()
{
    // The warning first (section 12.1): Reset alone on the left, Cancel on the right; Cancel is what Enter and Esc
    // choose
    CMessageBox ask(CMessageBox::Warning, tr("Factory reset"),
                    tr("Every profile, template and setting will be deleted. Backup your data first if you want to "
                       "keep them. A factory reset cannot be undone."),
                    CMessageBox::Cancel, this);
    QPushButton* reset = ask.addButton(tr("Reset"), CMessageBox::ResetRole);
    ask.setDefaultButton(CMessageBox::Cancel);
    ask.setEscapeButton(CMessageBox::Cancel);
    ask.exec();
    if (ask.clickedButton() == reset)
        emit factoryResetRequested();
}

void GeneralSection::fitUpdates()
{
    m_updates->setFixedWidth(qRound(m_updates->QComboBox::sizeHint().width() * updatesWider));
}

void GeneralSection::showUpdateAnswer()
{
    if (m_context.updater == nullptr)
        return;
    using State = Updater::State;
    const State state = m_context.updater->state();
    m_checkNow->setEnabled(state != State::Checking);
    // A found update is offered in its own dialog box; the other answers stand here (section 11.1 item 5)
    const bool own = state == State::Checking || state == State::Current || state == State::Unreachable
                     || state == State::NotInstalled;
    m_updateAnswer->setText(own && m_asked ? m_context.updater->message() : QString());
}

void GeneralSection::revert()
{
    m_context.appearance.setLanguage(m_languageBefore);
    m_context.appearance.setTheme(m_themeBefore);
    m_context.appearance.setScale(m_scaleBefore);
}

SettingsSection* createGeneralSection(const SettingsContext& context)
{
    return new GeneralSection(context);
}

} // namespace chrono_disk_map
