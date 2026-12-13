#include "settings/settings_window.h"

#include "language_switch.h"
#include "window_place.h"

#include "fixed_dialog.h"
#include "settings/appearance.h"
#include "settings/section_general.h"
#include "settings/settings_sections.h"

#include "settings/program_scale.h"

#include "settings/scaled_sizes.h"

#include <QAbstractButton>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QCloseEvent>
#include <QDialogButtonBox>
#include <QEvent>
#include <QKeyEvent>
#include "ui/c_message_box.h"
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QStyle>
#include <QResizeEvent>
#include <QScreen>
#include <QGridLayout>
#include <QScrollArea>
#include <QSettings>
#include <QStackedWidget>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// settings_window.cpp 2.0.48

// --- Version history ----------------------------------------------------
// v2.0.48: Deleted when it closes: shown again, it kept the values that were discarded (the owner)
// v1.0.46: Page Up and Page Down go to the section above and below, outside a number field (the owner)
// v1.0.43: The keyboard shortcuts in the sections' context
// v1.0.41: First and smallest 760 x 529: the slider now draws 22 pixels high (its whole height, handle included)
// v1.0.40: CMessageBox in place of QMessageBox (application-requirements.md 2.1)
// v1.0.38: First and smallest 760 x 526: added up from the gaps of section 4, measured from what is drawn
// v1.0.37: First and smallest 760 x 566: General fits exactly, the Factory reset frame level with the sidebar
// v1.0.36: First and smallest 760 x 563 at 100%, the content only, without the title bar
// v1.0.33: The Updater for General > Check Now; the factory reset of General
// v1.0.31: Adapted from Chrono IP Scanner 1.5.131: the sections of Chrono Disk Map, its map settings shown at once
// v1.5.131: A window; its title without the version; the sidebar at least 160 px; the Restore defaults question and
//           the Unsaved changes warning on Cancel, Esc and the close button (application-requirements.md, changelist CO)
// v1.3.111: Its title, the section names and Restore Defaults follow a change of language (changelist BW)
// v1.3.109: Every shown text translatable, in one sentence with %1 where it was joined, counts with %n (changelist BT)
// v1.2.96: Apply is greyed while no change is pending
// v1.2.87: Apply, where the desktop puts it: what OK does, without closing
// v1.1.70: Restore Defaults asks first; no message after it
// v1.1.66: First 960 by 640, smallest 720 by 640, the title bar included
// v1.1.64: 18 pixels between the sidebar and the section, 24 above the buttons, Restore Defaults at the left
// v1.0.58: A margin of 12 pixels on all four sides; the button row has none of its own
// v1.0.53: Room above the buttons; their right edge on the sections' right edge, as much room below
// v1.0.51: Enter never presses OK; Esc asks first when something was changed
// v1.0.47: Profiles and Services are one section: no link between them any more
// v1.0.43: A double-click on a service in Profiles shows it in Services
// v1.0.35: An edit not saved yet is asked about on OK, Cancel and closing
// v0.0.22: Centred on the main window the first time
// v0.0.3: Initial release, adapted from Chrono Rename; it also keeps its place

namespace chrono_disk_map {

namespace {

// The size the person chose. Up to 1.0.37 every close saved the size under another key, chosen or not: that one is
// dropped, so that everyone gets General's exact fit until they choose a size themselves.
constexpr QLatin1StringView sizeKey("settings-window/chosen-size-at-full-scale");
constexpr QLatin1StringView oldSizeKey("settings-window/size-at-full-scale");
constexpr QLatin1StringView positionKey("settings-window/position");
// At 100%, the window's content only, without the title bar (application-requirements.md 2.2 item 3: each program
// chooses its own). The height is General's exact fit, the bottom line of the Factory reset frame level with the
// bottom of the list of sections (the owner, 13 December 2026), added up from the gaps of sections 3.3 and 4 and what
// Noto Sans 10pt and the controls draw:
//   12 window edge
//   17 Language: the top of its box (on the list's top line) down to the bottom of its text
//   6 + 52 gap A, frame: outline 1, 12, dropdown 26, 12, outline 1
//   18 + 10 + 6 + 84 gap B, Theme's text, gap A, frame: 1, 12, three round buttons 16 + 6 + 14 + 6 + 16, 12, 1
//   18 + 13 + 6 + 48 gap B, UI scaling's text, gap A, frame: 1, 12, slider 22, 12, 1
//   18 + 13 + 6 + 52 gap B, Check for updates' text, gap A, frame: 1, 12, dropdown and Check Now 26, 12, 1
//   18 + 12 + 6 + 52 gap B, Factory reset's text, gap A, frame: 1, 12, Delete All Settings 26, 12, 1
//   24 + 26 + 12 above the buttons, the buttons, window edge
//   = 529
// Text and controls do not grow exactly with the UI scaling, so at other scales the smallest height is measured from
// General as it is laid out (keepSmallest); at 100% that gives these 529.
constexpr QSize firstSize(760, 529);
constexpr QSize smallestSize(760, 529);
constexpr double largestPartOfScreen = 0.9;

} // namespace

SettingsWindow::SettingsWindow(QSettings& settings, Appearance& appearance, const AppSettings& map, Updater* updater,
                               QWidget* parent, KeyboardShortcuts* shortcuts)
    : QDialog(parent)
    , m_map(map)
    , m_savedMap(map)
    , m_context{.settings = settings, .appearance = appearance, .map = m_map, .savedMap = m_savedMap,
                .showMap = [this] { emit mapShown(m_map); }, .updater = updater, .shortcuts = shortcuts}
    , m_sidebar(new QListWidget)
    , m_pages(new QStackedWidget)
{
    // A window, never a dialog box (application-requirements.md, section 2.2): minimize, maximize and close.
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint);
    const SettingsContext& context = m_context;
    for (const SettingsSectionEntry& entry : settingsSectionEntries()) {
        SettingsSection* section = entry.create(context);
        section->load();
        section->rememberFields();
        section->watchFields();
        connect(section, &SettingsSection::changed, this, [this, section] { sectionChanged(section); });
        if (auto* general = qobject_cast<GeneralSection*>(section)) {
            connect(general, &GeneralSection::factoryResetRequested, this, &SettingsWindow::factoryResetRequested);
            m_general = general;
            general->installEventFilter(this);
        }
        auto* area = new QScrollArea;
        area->setWidgetResizable(true);
        area->setFrameShape(QFrame::NoFrame);
        area->setWidget(section);
        m_pages->addWidget(area);
        m_sidebar->addItem(QString());
        m_ids.append(entry.id);
        m_sections.append(section);
    }
    m_sidebar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    m_sidebar->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    // OK, Apply and Cancel in the order of the desktop's own dialogs.
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Apply | QDialogButtonBox::Cancel);
    auto* restore = new QPushButton;

    // The spacing standard (APPLICATION-REQUIREMENTS.md, section 2.5, and its picture): 12 pixels at 100% on all
    // four sides, 18 between the sidebar and the section, 24 above the buttons, 6 between two buttons; all scaled.
    // The buttons stand under the section: Restore Defaults where its content starts, OK, Apply and Cancel where it
    // ends.
    auto* bottom = new QHBoxLayout;
    bottom->addWidget(restore);
    bottom->addStretch(1);
    bottom->addWidget(buttons);
    auto* layout = new QGridLayout(this);
    setScaledMargins(layout, QMargins(12, 12, 12, 12));
    whenScaled(layout, [layout, bottom] {
        layout->setHorizontalSpacing(scaledSize(18));
        layout->setVerticalSpacing(scaledSize(24));
        bottom->setSpacing(scaledSize(6));
    });
    layout->addWidget(m_sidebar, 0, 0);
    layout->addWidget(m_pages, 0, 1);
    layout->addLayout(bottom, 1, 1);
    layout->setRowStretch(0, 1);
    layout->setColumnStretch(1, 1);

    // Enter never presses a button of the window by itself (keyPressEvent): none, in the sections either, is drawn as
    // the one Enter presses.
    for (QPushButton* each : findChildren<QPushButton*>()) {
        each->setAutoDefault(false);
        each->setDefault(false);
    }
    connect(m_sidebar, &QListWidget::currentRowChanged, m_pages, &QStackedWidget::setCurrentIndex);
    // Page Up and Page Down go to the section above and below, wherever the focus is in the window (the owner,
    // 13 December 2026): seen before the field that has the focus gets them (eventFilter)
    qApp->installEventFilter(this);
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsWindow::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &SettingsWindow::cancel);
    m_apply = buttons->button(QDialogButtonBox::Apply);
    connect(m_apply, &QPushButton::clicked, this, &SettingsWindow::apply);
    // Nothing to apply yet (the owner, 4 December 2026).
    showApply();
    connect(restore, &QPushButton::clicked, this, &SettingsWindow::restoreDefaults);
    // After every widget has its new font, in whatever order they get it.
    connect(&context.appearance, &Appearance::scaleChanged, this, &SettingsWindow::fitToScale);

    m_sidebar->setCurrentRow(0);
    // In the language in use, also after it changes in Settings > General; the sidebar as wide as its longest name.
    showTranslated(this, [this, restore] {
        // The program's name stays as it is in every language (application-requirements.md 1)
        setWindowTitle(tr("%1 - Settings").arg(QStringLiteral("Chrono Disk Map")));
        const QList<SettingsSectionEntry> entries = settingsSectionEntries();
        for (int row = 0; row < m_sidebar->count() && row < entries.size(); ++row) {
            m_sidebar->item(row)->setText(QCoreApplication::translate("SettingsSections", entries.at(row).caption));
        }
        restore->setText(tr("Restore Defaults"));
        fitSidebar();
    });
    context.settings.remove(oldSizeKey);
    m_sizeAtFullScale = context.settings.value(sizeKey, QSizeF(firstSize)).toSizeF();
    m_sizeChosen = context.settings.contains(sizeKey);
    // A size the settings file lost or damaged gives the first size.
    if (m_sizeAtFullScale.isEmpty()) {
        m_sizeAtFullScale = QSizeF(firstSize);
        m_sizeChosen = false;
    }
    resizeToScale();
    // Its place as it was left (REQUIREMENTS.md, Part A section 3), as long as that place is on a screen now.
    const QPoint kept = context.settings.value(positionKey).toPoint();
    if (context.settings.contains(positionKey) && QGuiApplication::screenAt(kept + QPoint(1, 1)) != nullptr) {
        move(kept);
    } else {
        // The first time (or a place no screen shows now): centred on the main window (Part A section 3).
        centreOnMainWindow(this);
    }
}

void SettingsWindow::showSection(const QString& id)
{
    if (const qsizetype row = m_ids.indexOf(id); row >= 0) {
        m_sidebar->setCurrentRow(static_cast<int>(row));
    }
}

QString SettingsWindow::currentSection() const
{
    return m_ids.value(m_sidebar->currentRow());
}

SettingsSection* SettingsWindow::section(const QString& id) const
{
    return m_sections.value(m_ids.indexOf(id));
}

void SettingsWindow::restoreDefaults()
{
    // Asked first, the same in every program and every section (application-requirements.md, section 5.3 rule 3);
    // Cancel is what Enter and Esc choose.
    CMessageBox ask(CMessageBox::Warning, tr("Restore defaults"), tr("Restore the default values on this page?"),
                    CMessageBox::Cancel, this);
    QPushButton* restore = ask.addButton(tr("Restore Defaults"), CMessageBox::AcceptRole);
    ask.setDefaultButton(CMessageBox::Cancel);
    ask.exec();
    if (ask.clickedButton() == restore) {
        m_sections.at(m_sidebar->currentRow())->showDefaults();
    }
}

void SettingsWindow::cancel()
{
    const bool changed = std::any_of(m_sections.cbegin(), m_sections.cend(),
                                     [](const SettingsSection* section) { return section->hasChanges(); });
    if (!changed) {
        reject();
        return;
    }
    // The warning on Cancel, Esc and the close button (application-requirements.md, section 5.3 rule 7): Discard
    // alone on the left, Save and Cancel on the right.
    CMessageBox ask(CMessageBox::Warning, tr("Unsaved changes"), tr("Save the changes you made in Settings?"),
                    CMessageBox::Save | CMessageBox::Cancel, this);
    QPushButton* discard = ask.addButton(tr("Discard"), CMessageBox::ResetRole);
    ask.setDefaultButton(CMessageBox::Cancel);
    ask.setEscapeButton(CMessageBox::Cancel);
    ask.exec();
    if (ask.clickedButton() == discard) {
        reject();
    } else if (ask.clickedButton() == ask.button(CMessageBox::Save)) {
        accept();
    }
}

void SettingsWindow::closeEvent(QCloseEvent* event)
{
    // The title bar's close button is a click on Cancel, warning included (section 5.3 rule 6).
    event->ignore();
    cancel();
}

void SettingsWindow::accept()
{
    if (apply()) {
        QDialog::accept();
    }
}

bool SettingsWindow::apply()
{
    for (SettingsSection* section : std::as_const(m_sections)) {
        if (!section->finishEditing()) {
            return false;
        }
    }
    for (SettingsSection* section : std::as_const(m_sections)) {
        section->apply();
        // What is saved now is what Esc compares with.
        section->rememberFields();
    }
    m_map.save();
    m_savedMap = m_map;
    emit mapSaved(m_map);
    showApply();
    emit applied();
    return true;
}

void SettingsWindow::sectionChanged(SettingsSection* section)
{
    // Every change takes effect at once, while the window is open (application-requirements.md 5.2)
    section->store();
    emit mapShown(m_map);
    showApply();
}

void SettingsWindow::showApply()
{
    // Before the buttons exist, a section that changes while it is built has nothing to show yet.
    if (m_apply == nullptr) {
        return;
    }
    m_apply->setEnabled(std::any_of(m_sections.cbegin(), m_sections.cend(),
                                    [](const SettingsSection* section) { return section->hasChanges(); }));
}

void SettingsWindow::reject()
{
    bool keep = false;
    for (SettingsSection* section : std::as_const(m_sections)) {
        if (!section->finishEditing()) {
            return;
        }
        keep = keep || section->keepsOnCancel();
    }
    // The person chose to save an edit: what they saved is kept, with the rest, as OK does.
    if (keep) {
        for (SettingsSection* section : std::as_const(m_sections)) {
            section->apply();
        }
        QDialog::accept();
        return;
    }
    for (SettingsSection* section : std::as_const(m_sections)) {
        section->revert();
    }
    // Every change since the last Apply is undone: the views show what was saved (5.3 item 4)
    m_map = m_savedMap;
    emit mapShown(m_map);
    QDialog::reject();
}

void SettingsWindow::done(int result)
{
    // Only a size the person chose: until then the window opens as small as General allows, at every scale
    if (m_sizeChosen) {
        m_context.settings.setValue(sizeKey, m_sizeAtFullScale);
    }
    m_context.settings.setValue(positionKey, pos());
    QDialog::done(result);
    // closeEvent takes every close event to ask about unsaved changes first, so WA_DeleteOnClose never acts and
    // done() only hides the window. Shown again, it would keep every value that was discarded and set it again at
    // the next touch; a window opened again is made new, from what is saved.
    if (testAttribute(Qt::WA_DeleteOnClose))
        deleteLater();
}

void SettingsWindow::showEvent(QShowEvent* event)
{
    QDialog::showEvent(event);
    layout()->activate();
    if (m_general != nullptr)
        m_general->measureDrawing();
    keepSmallest();
    // The button box makes OK the default as it is shown, before this: taken back, Enter never presses OK.
    for (QPushButton* each : findChildren<QPushButton*>()) {
        each->setDefault(false);
    }
}

void SettingsWindow::keyPressEvent(QKeyEvent* event)
{
    // A lot can be changed here, over a long time: Enter never closes the window (the owner, 2 December 2026). On a
    // push button that has the focus it presses that button; OK only when OK has the focus. A tick box or a round
    // button is left alone, as Qt leaves it.
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (auto* button = qobject_cast<QPushButton*>(focusWidget()); button != nullptr && button->isEnabled()) {
            button->click();
        }
        event->accept();
        return;
    }
    // Esc is a click on Cancel (section 5.3 rule 5).
    if (event->key() == Qt::Key_Escape && event->modifiers() == Qt::NoModifier) {
        event->accept();
        cancel();
        return;
    }
    QDialog::keyPressEvent(event);
}

void SettingsWindow::changeEvent(QEvent* event)
{
    QDialog::changeEvent(event);
    if (event->type() == QEvent::FontChange) {
        fitSidebar();
    }
}

void SettingsWindow::fitSidebar()
{
    // At least 160 pixels at 100%, wider when the longest name needs it, with 12 pixels after that name
    // (application-requirements.md, section 3.2 item 4).
    constexpr int narrowest = 160;
    constexpr int afterName = 12;
    m_sidebar->setFixedWidth(qMax(scaledSize(narrowest), m_sidebar->sizeHintForColumn(0) + 2 * m_sidebar->frameWidth()
                                                             + scaledSize(afterName)));
}

QSize SettingsWindow::withinScreen(const QSize& size) const
{
    return screen() == nullptr ? size : size.boundedTo(screen()->availableGeometry().size() * largestPartOfScreen);
}

void SettingsWindow::fitToScale()
{
    m_fitting = true;
    QMetaObject::invokeMethod(this, [this] {
        fitSidebar();
        layout()->activate();
        if (m_general != nullptr)
            m_general->measureDrawing();
        keepSmallest();
        resizeToScale();
        m_fitting = false;
    }, Qt::QueuedConnection);
}

void SettingsWindow::resizeToScale()
{
    // From the person's own size, so that going up and down again ends where it began.
    m_givenSize = m_sizeChosen ? withinScreen((m_sizeAtFullScale * m_context.appearance.scale() / 100.0).toSize())
                               : withinScreen(QSize(scaledSize(firstSize.width()),
                                                    isVisible() ? minimumHeight() : scaledSize(firstSize.height())));
    layout()->activate();
    resize(m_givenSize);
}

void SettingsWindow::keepSmallest()
{
    // As high as General needs, so that the bottom line of its last frame is level with the bottom of the list of
    // sections: the window's edges, General's page, the room above the buttons and the buttons (the owner, 13
    // December 2026).
    int height = scaledSize(smallestSize.height());
    const auto* grid = qobject_cast<QGridLayout*>(layout());
    if (m_general != nullptr && grid != nullptr && grid->itemAtPosition(1, 1) != nullptr) {
        const QMargins margins = grid->contentsMargins();
        height = margins.top() + m_general->sizeHint().height() + grid->verticalSpacing()
               + grid->itemAtPosition(1, 1)->sizeHint().height() + margins.bottom();
    }
    // Never more than the screen holds, so that the window can always be made to fit and its buttons stay in reach.
    const QSize smallest = withinScreen(QSize(scaledSize(smallestSize.width()), height));
    // The first size is the smallest one until the person chooses another; set first, so that the resize this causes
    // is not taken for the person's own
    if (!m_sizeChosen) {
        m_givenSize = smallest;
    }
    setMinimumSize(smallest);
    if (!m_sizeChosen && isVisible() && size() != smallest) {
        layout()->activate();
        resize(smallest);
    }
}

bool SettingsWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::KeyPress && changesSection(watched, static_cast<QKeyEvent*>(event)))
        return true;
    if (watched == m_general && event->type() == QEvent::LayoutRequest)
        QMetaObject::invokeMethod(this, &SettingsWindow::keepSmallest, Qt::QueuedConnection);
    return QDialog::eventFilter(watched, event);
}

bool SettingsWindow::changesSection(QObject* receiver, const QKeyEvent* key)
{
    const bool up = key->key() == Qt::Key_PageUp;
    if ((!up && key->key() != Qt::Key_PageDown) || (key->modifiers() & ~Qt::KeypadModifier) != Qt::NoModifier)
        return false;
    // Only for this window: its dialog boxes, message boxes and open dropdown lists keep their own keys
    auto* widget = qobject_cast<QWidget*>(receiver);
    if (widget == nullptr || widget->window() != this)
        return false;
    // A number field keeps Page Up and Page Down; its text field is inside it
    for (const QWidget* at = widget; at != nullptr && at != this; at = at->parentWidget())
        if (qobject_cast<const QAbstractSpinBox*>(at) != nullptr)
            return false;
    // At the first and the last section nothing happens
    const int row = m_sidebar->currentRow() + (up ? -1 : 1);
    if (row >= 0 && row < m_sidebar->count())
        m_sidebar->setCurrentRow(row);
    return true;
}

void SettingsWindow::resizeEvent(QResizeEvent* event)
{
    QDialog::resizeEvent(event);
    if (isVisible() && !m_fitting && event->size() != m_givenSize) {
        m_sizeAtFullScale = QSizeF(event->size()) * 100.0 / m_context.appearance.scale();
        m_sizeChosen = true;
        m_givenSize = {};
    }
}

} // namespace chrono_disk_map
