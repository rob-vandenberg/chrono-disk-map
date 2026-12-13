#include "core/scanner.h"
#include "core/us_english.h"
#include "ui/app_settings.h"
#include "ui/main_window.h"
#include "ui/updater.h"
#include "ui/view_manager.h"
#include "ui/view_window.h"
#include "ui/settings/appearance.h"
#include "ui/settings/settings_sections.h"
#include "ui/settings/settings_window.h"
#include "ui/settings/theme.h"

#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QLineEdit>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include "ui/c_message_box.h"
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSignalSpy>
#include <QSlider>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QPointer>
#include <QStyle>
#include <QStyleOptionSlider>
#include <QTimer>

#include <algorithm>

// --- Version ------------------------------------------------------------
// test_settings_window.cpp 2.0.54

// --- Version history ----------------------------------------------------
// v2.0.54: A scroll bar of section 2.6: no arrows, the groove the whole bar, a pill handle 2 pixels in from its sides
// v2.0.52: A scroll bar's 2 pixels of room on its sides only, none at its ends
// v2.0.50: Check Now's answer leaves the window's height and scroll bar alone; 2 pixels of room around a scroll bar
// v2.0.48: A discarded scale is not shown again; Check Now's answer only after a click in this window
// v2.0.47: The 13 languages, the one in use at the top; a language shown at once, Cancel and Restore Defaults
// v1.0.46: Page Up and Page Down change the section outside a number field
// v1.0.43: Keyboard shortcuts in the section list
// v1.0.40: CMessageBox in place of QMessageBox (application-requirements.md 2.1)
// v1.0.33: The factory reset warning
// v1.0.32: Settings > General: Language, Theme and UI scaling
// v1.0.31: Initial release: the Settings window of application-requirements.md, with the sections of Chrono Disk Map

using namespace chrono_disk_map;

namespace {

// Clicks the button with these words in the message box that opens next
void answerNextBox(const QString& words)
{
    QTimer::singleShot(0, [words] {
        auto* box = qobject_cast<CMessageBox*>(QApplication::activeModalWidget());
        QVERIFY(box);
        for (QAbstractButton* button : box->buttons())
            if (button->text() == words) {
                button->click();
                return;
            }
        QFAIL(qPrintable(QStringLiteral("No button \"%1\"").arg(words)));
    });
}

QPushButton* buttonNamed(const QWidget& window, const QString& words)
{
    for (QPushButton* button : window.findChildren<QPushButton*>())
        if (button->text() == words)
            return button;
    return nullptr;
}

} // namespace

class TestSettingsWindow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void the_sections_stand_in_their_order_and_general_opens_first();
    void a_change_is_shown_at_once_and_apply_saves_it();
    void a_change_set_back_by_hand_greys_apply_again();
    void cancel_asks_first_and_discard_puts_back_what_was_saved();
    void cancel_with_save_keeps_the_changes();
    void restore_defaults_touches_the_active_section_only();
    void enter_never_presses_ok_and_esc_is_cancel();
    void page_up_and_page_down_change_the_section_outside_a_number_field();
    void the_map_colours_count_as_changes();
    void a_red_filter_takes_the_new_theme_s_danger_colour();
    void closing_the_main_window_asks_about_unsaved_settings_first();
    void general_offers_13_languages_the_three_themes_and_the_scale();
    void a_language_shows_at_once_and_cancel_puts_the_old_one_back();
    void the_language_in_use_stands_at_the_top_and_restore_defaults_takes_the_computer_s();
    void the_theme_and_scale_show_at_once_and_cancel_puts_them_back();
    void apply_stores_the_theme_and_scale_that_changed_only();
    void the_factory_reset_asks_first_and_cancel_deletes_nothing();
    void a_discarded_scale_is_not_shown_again_when_settings_opens_again();
    void check_now_s_answer_is_gone_when_settings_opens_again();
    void check_now_s_answer_changes_neither_the_height_nor_the_scroll_bar();
    void a_scroll_bar_has_no_arrows_and_a_pill_handle_2_pixels_in_from_its_sides();

private:
    QTemporaryDir m_folder;
    std::unique_ptr<QSettings> m_store;
    std::unique_ptr<Appearance> m_appearance;
};

void TestSettingsWindow::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    installUsEnglish();
    useProgramFont();
    QVERIFY(m_folder.isValid());
    m_store = std::make_unique<QSettings>(m_folder.filePath(QStringLiteral("settings.conf")), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_store, Theme::Light);
}

void TestSettingsWindow::the_sections_stand_in_their_order_and_general_opens_first()
{
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    QCOMPARE(window.windowTitle(), QStringLiteral("Chrono Disk Map - Settings"));
    auto* sidebar = window.findChild<QListWidget*>();
    QVERIFY(sidebar);
    QStringList names;
    for (int row = 0; row < sidebar->count(); ++row)
        names << sidebar->item(row)->text();
    QCOMPARE(names, QStringList({QStringLiteral("General"), QStringLiteral("Geometry"), QStringLiteral("Animation"),
                                 QStringLiteral("Behavior"), QStringLiteral("Look"), QStringLiteral("Styles"),
                                 QStringLiteral("Keyboard shortcuts")}));
    QCOMPARE(window.currentSection(), settings_sections::general);
    QVERIFY(window.windowFlags() & Qt::WindowMaximizeButtonHint);  // a window, never a dialog box
    QVERIFY(buttonNamed(window, QStringLiteral("Restore Defaults")));
}

void TestSettingsWindow::a_change_is_shown_at_once_and_apply_saves_it()
{
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    window.show();
    QSignalSpy shown(&window, &SettingsWindow::mapShown);
    QSignalSpy saved(&window, &SettingsWindow::mapSaved);
    QPushButton* apply = buttonNamed(window, QStringLiteral("Apply"));
    QVERIFY(apply);
    QVERIFY(!apply->isEnabled());  // nothing changed yet
    window.findChild<QSlider*>(QStringLiteral("levelContrast"))->setValue(80);
    QCOMPARE(shown.count(), 1);
    QCOMPARE(shown.last().first().value<AppSettings>().levelContrast, 80);
    QVERIFY(apply->isEnabled());
    QVERIFY(saved.isEmpty());
    apply->click();
    QCOMPARE(saved.count(), 1);
    QCOMPARE(saved.last().first().value<AppSettings>().levelContrast, 80);
    QVERIFY(!apply->isEnabled());
    QVERIFY(window.isVisible());  // Apply leaves the window open
    QCOMPARE(AppSettings::load().levelContrast, 80);
    AppSettings().save();
}

void TestSettingsWindow::a_change_set_back_by_hand_greys_apply_again()
{
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    QPushButton* apply = buttonNamed(window, QStringLiteral("Apply"));
    auto* check = window.findChild<QCheckBox*>(QStringLiteral("dropShadow"));
    QVERIFY(check);
    check->setChecked(!check->isChecked());
    QVERIFY(apply->isEnabled());
    check->setChecked(!check->isChecked());
    QVERIFY(!apply->isEnabled());
}

void TestSettingsWindow::cancel_asks_first_and_discard_puts_back_what_was_saved()
{
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    window.show();
    QSignalSpy shown(&window, &SettingsWindow::mapShown);
    window.findChild<QSlider*>(QStringLiteral("borderContrast"))->setValue(10);
    answerNextBox(QStringLiteral("Discard"));
    window.cancel();
    QVERIFY(!window.isVisible());
    QCOMPARE(shown.last().first().value<AppSettings>().borderContrast, AppSettings().borderContrast);
}

void TestSettingsWindow::cancel_with_save_keeps_the_changes()
{
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    window.show();
    QSignalSpy saved(&window, &SettingsWindow::mapSaved);
    window.findChild<QSlider*>(QStringLiteral("haloLevels"))->setValue(90);
    answerNextBox(QStringLiteral("Save"));
    window.cancel();
    QVERIFY(!window.isVisible());
    QCOMPARE(saved.count(), 1);
    QCOMPARE(saved.last().first().value<AppSettings>().haloLevels, 90);
    AppSettings().save();
}

void TestSettingsWindow::restore_defaults_touches_the_active_section_only()
{
    AppSettings changed;
    changed.levelContrast = 90;
    changed.elementProportions = 10;
    SettingsWindow window(*m_store, *m_appearance, changed);
    window.show();
    QSignalSpy shown(&window, &SettingsWindow::mapShown);
    window.showSection(settings_sections::look);
    answerNextBox(QStringLiteral("Restore Defaults"));
    window.restoreDefaults();
    QCOMPARE(window.findChild<QSlider*>(QStringLiteral("levelContrast"))->value(), AppSettings().levelContrast);
    QCOMPARE(window.findChild<QSlider*>(QStringLiteral("elementProportions"))->value(), 10);
    QCOMPARE(shown.last().first().value<AppSettings>().levelContrast, AppSettings().levelContrast);
    QVERIFY(buttonNamed(window, QStringLiteral("Apply"))->isEnabled());  // nothing is saved by it
}

void TestSettingsWindow::page_up_and_page_down_change_the_section_outside_a_number_field()
{
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    auto* sidebar = window.findChild<QListWidget*>();
    QVERIFY(sidebar);
    // From the sidebar; nothing at the first section
    QTest::keyClick(sidebar, Qt::Key_PageUp);
    QCOMPARE(window.currentSection(), settings_sections::general);
    QTest::keyClick(sidebar, Qt::Key_PageDown);
    QCOMPARE(window.currentSection(), settings_sections::geometry);
    // From the UI scaling slider, whose value stays
    window.showSection(settings_sections::general);
    QSlider* scale = window.section(settings_sections::general)->findChild<QSlider*>();
    QVERIFY(scale);
    const int scaleBefore = scale->value();
    QTest::keyClick(scale, Qt::Key_PageDown);
    QCOMPARE(window.currentSection(), settings_sections::geometry);
    QCOMPARE(scale->value(), scaleBefore);
    // From a map slider, whose value stays
    QSlider* contrast = window.findChild<QSlider*>(QStringLiteral("levelContrast"));
    QVERIFY(contrast);
    window.showSection(settings_sections::look);
    const int contrastBefore = contrast->value();
    QTest::keyClick(contrast, Qt::Key_PageUp);
    QCOMPARE(window.currentSection(), settings_sections::behavior);
    QCOMPARE(contrast->value(), contrastBefore);
    // From the class list on Styles, and nothing after the last section
    window.showSection(settings_sections::styles);
    auto* classes = window.section(settings_sections::styles)->findChild<QListWidget*>();
    QVERIFY(classes);
    QTest::keyClick(classes, Qt::Key_PageDown);
    QCOMPARE(window.currentSection(), settings_sections::keyboardShortcuts);
    QTest::keyClick(classes, Qt::Key_PageDown);
    QCOMPARE(window.currentSection(), settings_sections::keyboardShortcuts);
    // A number field keeps the keys
    window.showSection(settings_sections::general);
    auto* number = new QSpinBox(window.section(settings_sections::general));
    number->setRange(0, 100);
    number->setValue(50);
    QTest::keyClick(number, Qt::Key_PageUp);
    QCOMPARE(number->value(), 60);
    QCOMPARE(window.currentSection(), settings_sections::general);
}

void TestSettingsWindow::enter_never_presses_ok_and_esc_is_cancel()
{
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTest::keyClick(&window, Qt::Key_Return);
    QVERIFY(window.isVisible());
    QTest::keyClick(&window, Qt::Key_Escape);  // nothing changed: closes at once
    QVERIFY(!window.isVisible());
}

void TestSettingsWindow::the_map_colours_count_as_changes()
{
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    QSignalSpy shown(&window, &SettingsWindow::mapShown);
    auto* style = window.findChild<QComboBox*>(QStringLiteral("defaultViewStyle"));
    QVERIFY(style);
    QCOMPARE(style->itemText(0), QStringLiteral("Flat colors"));
    style->setCurrentIndex(1);
    QCOMPARE(shown.last().first().value<AppSettings>().defaultViewStyle, 1);
    QVERIFY(buttonNamed(window, QStringLiteral("Apply"))->isEnabled());
    window.findChild<QAbstractButton*>(QStringLiteral("addClass"))->click();
    QCOMPARE(shown.last().first().value<AppSettings>().fileClasses.size(), AppSettings().fileClasses.size() + 1);
}

void TestSettingsWindow::a_red_filter_takes_the_new_theme_s_danger_colour()
{
    QTemporaryDir place;
    QFile file(place.filePath(QStringLiteral("notes.txt")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(QByteArray(100, 'x'));
    file.close();
    AppSettings settings;
    MainWindow main;
    ViewManager views(&main, settings);
    main.show();
    ViewWindow* view = views.openView(place.path());
    QVERIFY(view);
    QSignalSpy finished(view->scanner(), &Scanner::finished);
    if (view->scanner()->isRunning())
        QVERIFY(finished.wait(20000));
    auto* field = view->findChild<QLineEdit*>();
    field->setText(QStringLiteral(":nosuchprefix:x"));
    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(field->palette().color(QPalette::Text), themeColour(ThemeColour::Danger, false));
    m_appearance->setTheme(Theme::Dark);
    QCOMPARE(field->palette().color(QPalette::Text), themeColour(ThemeColour::Danger, true));
    m_appearance->setTheme(Theme::Light);
}

void TestSettingsWindow::closing_the_main_window_asks_about_unsaved_settings_first()
{
    AppSettings settings;
    MainWindow main;
    ViewManager views(&main, settings);
    views.setAppearance(m_store.get(), m_appearance.get());
    main.show();
    views.showPreferences();
    auto* window = main.findChild<SettingsWindow*>();
    QVERIFY(window && window->isVisible());
    window->findChild<QSlider*>(QStringLiteral("levelContrast"))->setValue(70);
    answerNextBox(QStringLiteral("Cancel"));
    main.close();
    QVERIFY(main.isVisible());  // Cancel: both stay open
    QVERIFY(window->isVisible());
    answerNextBox(QStringLiteral("Discard"));
    main.close();
    QVERIFY(!main.isVisible());
    QCOMPARE(settings.levelContrast, AppSettings().levelContrast);
}

void TestSettingsWindow::general_offers_13_languages_the_three_themes_and_the_scale()
{
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    auto* language = window.findChild<QComboBox*>(QStringLiteral("language"));
    QVERIFY(language);
    // Each in its own words; the one in use first, then the others in the order of their names
    QStringList names;
    for (int index = 0; index < language->count(); ++index)
        names << language->itemText(index);
    QCOMPARE(names, QStringList({QStringLiteral("English (United States)"), QStringLiteral("Dansk"),
                                 QStringLiteral("Deutsch"), QStringLiteral("English (United Kingdom)"),
                                 QStringLiteral("Español"), QStringLiteral("Français"), QStringLiteral("Italiano"),
                                 QStringLiteral("Nederlands"), QStringLiteral("Norsk bokmål"),
                                 QStringLiteral("Português (Portugal)"), QStringLiteral("Suomi"),
                                 QStringLiteral("Svenska"), QStringLiteral("日本語")}));
    QStringList others = names.mid(1);
    std::sort(others.begin(), others.end());
    QCOMPARE(others, names.mid(1));
    QCOMPARE(language->currentData().toString(), QStringLiteral("en_US"));
    QCOMPARE(language->maxVisibleItems(), 20);
    QCOMPARE(window.findChild<QRadioButton*>(QStringLiteral("themeLight"))->text(), QStringLiteral("Light"));
    QCOMPARE(window.findChild<QRadioButton*>(QStringLiteral("themeDark"))->text(), QStringLiteral("Dark"));
    QCOMPARE(window.findChild<QRadioButton*>(QStringLiteral("themeSystem"))->text(), QStringLiteral("Follow the system"));
    QVERIFY(window.findChild<QRadioButton*>(QStringLiteral("themeLight"))->isChecked());
    auto* scale = window.findChild<QSlider*>(QStringLiteral("scale"));
    QCOMPARE(scale->minimum(), 50);
    QCOMPARE(scale->maximum(), 200);
    QCOMPARE(scale->singleStep(), 5);
    QCOMPARE(scale->tickInterval(), 25);
    QCOMPARE(scale->value(), 100);
}

void TestSettingsWindow::a_language_shows_at_once_and_cancel_puts_the_old_one_back()
{
    AppSettings settings;
    MainWindow main;
    ViewManager views(&main, settings);
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    window.show();
    auto* language = window.findChild<QComboBox*>(QStringLiteral("language"));
    language->setCurrentIndex(language->findData(QStringLiteral("de")));
    QCOMPARE(m_appearance->language(), QStringLiteral("de"));
    QCoreApplication::processEvents();  // Qt tells every window of the new language with a posted event
    // Both the Settings window and the main window speak German at once
    QCOMPARE(window.findChild<QRadioButton*>(QStringLiteral("themeLight"))->text(), QStringLiteral("Hell"));
    QCOMPARE(main.menuBar()->actions().first()->menu()->title(), QStringLiteral("Datei"));
    QVERIFY(buttonNamed(window, QStringLiteral("Abbrechen")));
    // The list keeps its order while languages are tried
    QCOMPARE(language->itemData(0).toString(), QStringLiteral("en_US"));
    QCOMPARE(m_store->value(QStringLiteral("appearance/language")).toString(), QStringLiteral("en_US"));
    answerNextBox(QStringLiteral("Verwerfen"));
    window.cancel();
    QCOMPARE(m_appearance->language(), QStringLiteral("en_US"));
    QCoreApplication::processEvents();
    QCOMPARE(main.menuBar()->actions().first()->menu()->title(), QStringLiteral("File"));
    QCOMPARE(m_store->value(QStringLiteral("appearance/language")).toString(), QStringLiteral("en_US"));
}

void TestSettingsWindow::the_language_in_use_stands_at_the_top_and_restore_defaults_takes_the_computer_s()
{
    {
        SettingsWindow window(*m_store, *m_appearance, AppSettings());
        window.show();
        auto* language = window.findChild<QComboBox*>(QStringLiteral("language"));
        language->setCurrentIndex(language->findData(QStringLiteral("nl")));
        window.accept();
        QCOMPARE(m_store->value(QStringLiteral("appearance/language")).toString(), QStringLiteral("nl"));
    }
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    window.show();
    auto* language = window.findChild<QComboBox*>(QStringLiteral("language"));
    QCOMPARE(language->itemText(0), QStringLiteral("Nederlands"));
    QCOMPARE(language->itemText(1), QStringLiteral("Dansk"));
    QCOMPARE(language->currentIndex(), 0);
    // The tests run with the computer's language set to US English (tests/CMakeLists.txt)
    answerNextBox(QStringLiteral("Standaard herstellen"));
    buttonNamed(window, QStringLiteral("Standaard herstellen"))->click();
    QCOMPARE(language->currentData().toString(), QStringLiteral("en_US"));
    QCOMPARE(m_appearance->language(), QStringLiteral("en_US"));
    // The theme the other tests start from
    window.findChild<QRadioButton*>(QStringLiteral("themeLight"))->click();
    window.accept();
    QCOMPARE(m_store->value(QStringLiteral("appearance/language")).toString(), QStringLiteral("en_US"));
}

void TestSettingsWindow::the_theme_and_scale_show_at_once_and_cancel_puts_them_back()
{
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    window.show();
    window.findChild<QRadioButton*>(QStringLiteral("themeDark"))->click();
    QCOMPARE(m_appearance->theme(), Theme::Dark);
    window.findChild<QSlider*>(QStringLiteral("scale"))->setValue(150);
    QCOMPARE(m_appearance->scale(), 150);
    QVERIFY(buttonNamed(window, QStringLiteral("Apply"))->isEnabled());
    answerNextBox(QStringLiteral("Discard"));
    window.cancel();
    QCOMPARE(m_appearance->theme(), Theme::Light);
    QCOMPARE(m_appearance->scale(), 100);
}

void TestSettingsWindow::apply_stores_the_theme_and_scale_that_changed_only()
{
    m_store->remove(QStringLiteral("appearance"));
    {
        // Light was asked for this run (as --light does) and is left alone: OK stores no theme
        SettingsWindow window(*m_store, *m_appearance, AppSettings());
        window.show();
        window.findChild<QSlider*>(QStringLiteral("levelContrast"))->setValue(33);
        window.accept();
        QVERIFY(!m_store->contains(QStringLiteral("appearance/theme")));
        QVERIFY(!m_store->contains(QStringLiteral("appearance/scale")));
        QCOMPARE(m_store->value(QStringLiteral("appearance/language")).toString(), QStringLiteral("en_US"));
    }
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    window.show();
    window.findChild<QRadioButton*>(QStringLiteral("themeDark"))->click();
    window.findChild<QSlider*>(QStringLiteral("scale"))->setValue(125);
    buttonNamed(window, QStringLiteral("Apply"))->click();
    QCOMPARE(m_store->value(QStringLiteral("appearance/theme")).toString(), QStringLiteral("dark"));
    QCOMPARE(m_store->value(QStringLiteral("appearance/scale")).toInt(), 125);
    window.findChild<QRadioButton*>(QStringLiteral("themeLight"))->click();
    window.findChild<QSlider*>(QStringLiteral("scale"))->setValue(100);
    window.accept();
    AppSettings().save();
}

void TestSettingsWindow::the_factory_reset_asks_first_and_cancel_deletes_nothing()
{
    m_store->setValue(QStringLiteral("updates/frequency"), 2);
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    QSignalSpy reset(&window, &SettingsWindow::factoryResetRequested);
    auto* erase = window.findChild<QPushButton*>(QStringLiteral("deleteAllSettings"));
    QVERIFY(erase);
    QCOMPARE(erase->text(), QStringLiteral("Delete All Settings"));
    QString title;
    QString text;
    QStringList buttons;
    QTimer::singleShot(0, [&] {
        auto* box = qobject_cast<CMessageBox*>(QApplication::activeModalWidget());
        QVERIFY(box);
        title = box->windowTitle();
        text = box->text();
        for (QAbstractButton* button : box->buttons())
            buttons << button->text();
        box->button(CMessageBox::Cancel)->click();
    });
    erase->click();
    QCOMPARE(title, QStringLiteral("Factory reset"));
    QCOMPARE(text, QStringLiteral("Every profile, template and setting will be deleted. Backup your data first if you "
                                  "want to keep them. A factory reset cannot be undone."));
    QVERIFY(buttons.contains(QStringLiteral("Reset")));
    QVERIFY(reset.isEmpty());
    QCOMPARE(m_store->value(QStringLiteral("updates/frequency")).toInt(), 2);
    answerNextBox(QStringLiteral("Reset"));
    erase->click();
    QCOMPARE(reset.count(), 1);
    m_store->remove(QStringLiteral("updates"));
}

void TestSettingsWindow::a_discarded_scale_is_not_shown_again_when_settings_opens_again()
{
    m_appearance->setScale(115);
    m_appearance->saveScale();
    AppSettings settings;
    MainWindow main;
    ViewManager views(&main, settings);
    views.setAppearance(m_store.get(), m_appearance.get());
    main.show();
    views.showPreferences();
    QPointer<SettingsWindow> window = main.findChild<SettingsWindow*>();
    QVERIFY(window);
    window->findChild<QSlider*>(QStringLiteral("scale"))->setValue(100);
    QCOMPARE(m_appearance->scale(), 100);
    answerNextBox(QStringLiteral("Discard"));
    window->close();
    QCOMPARE(m_appearance->scale(), 115);
    // Closed, the window is gone; opened again it is made new from what is saved
    QTRY_VERIFY(window.isNull());
    views.showPreferences();
    auto* again = main.findChild<SettingsWindow*>();
    QVERIFY(again);
    auto* slider = again->findChild<QSlider*>(QStringLiteral("scale"));
    QCOMPARE(slider->value(), 115);
    // A click on the handle keeps the saved scale
    const QStyle* style = slider->style();
    QStyleOptionSlider option;
    option.initFrom(slider);
    option.minimum = slider->minimum();
    option.maximum = slider->maximum();
    option.sliderPosition = slider->value();
    option.sliderValue = slider->value();
    option.orientation = slider->orientation();
    const QRect handle = style->subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderHandle, slider);
    QTest::mouseClick(slider, Qt::LeftButton, {}, handle.center());
    QCOMPARE(m_appearance->scale(), 115);
    again->close();
    QTRY_VERIFY(main.findChild<SettingsWindow*>() == nullptr);
    m_appearance->setScale(100);
    m_appearance->saveScale();
}

void TestSettingsWindow::check_now_s_answer_is_gone_when_settings_opens_again()
{
    QTemporaryDir folder;
    QSettings updates(folder.filePath(QStringLiteral("updates.conf")), QSettings::IniFormat);
    Updater updater(updates);
    updater.setInstallKindForTests(InstallKind::None);
    AppSettings settings;
    MainWindow main;
    ViewManager views(&main, settings);
    views.setAppearance(m_store.get(), m_appearance.get());
    views.setUpdater(&updater);
    main.show();
    views.showPreferences();
    QPointer<SettingsWindow> window = main.findChild<SettingsWindow*>();
    auto* answer = window->findChild<QLabel*>(QStringLiteral("updateAnswer"));
    QVERIFY(answer->text().isEmpty());
    window->findChild<QPushButton*>(QStringLiteral("checkNow"))->click();
    QVERIFY(answer->text().startsWith(QStringLiteral("This copy was not installed from a package")));
    window->close();
    QTRY_VERIFY(window.isNull());
    // The checker still knows its answer; a window opened again does not show it until Check Now is clicked
    QCOMPARE(updater.state(), Updater::State::NotInstalled);
    views.showPreferences();
    window = main.findChild<SettingsWindow*>();
    answer = window->findChild<QLabel*>(QStringLiteral("updateAnswer"));
    QVERIFY(answer->text().isEmpty());
    window->findChild<QPushButton*>(QStringLiteral("checkNow"))->click();
    QVERIFY(!answer->text().isEmpty());
    window->close();
    QTRY_VERIFY(window.isNull());
}

void TestSettingsWindow::check_now_s_answer_changes_neither_the_height_nor_the_scroll_bar()
{
    m_appearance->setScale(100);
    SettingsWindow window(*m_store, *m_appearance, AppSettings());
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QCoreApplication::processEvents();
    auto* answer = window.findChild<QLabel*>(QStringLiteral("updateAnswer"));
    QScrollArea* page = nullptr;
    for (QWidget* at = answer; at != nullptr && page == nullptr; at = at->parentWidget())
        page = qobject_cast<QScrollArea*>(at);
    QVERIFY(page);
    const int height = window.height();
    QVERIFY(!page->verticalScrollBar()->isVisible());
    // An answer that fits on its line
    answer->setText(QStringLiteral("You have the newest version, 2.0.49."));
    for (int turn = 0; turn < 5; ++turn)
        QCoreApplication::processEvents();
    QCOMPARE(window.height(), height);
    QVERIFY(!page->verticalScrollBar()->isVisible());
}

void TestSettingsWindow::a_scroll_bar_has_no_arrows_and_a_pill_handle_2_pixels_in_from_its_sides()
{
    // application-requirements.md 2.6: no arrows, no border, the groove the whole bar, the handle a pill 2 pixels in
    // from both sides and reaching the ends; 18 pixels thick at 100%, as before
    m_appearance->setScale(100);
    QScrollBar bar(Qt::Vertical);
    QCOMPARE(bar.sizeHint().width(), 18);
    bar.resize(18, 200);
    bar.setRange(0, 100);
    bar.setPageStep(100);
    QStyleOptionSlider option;
    option.initFrom(&bar);
    option.orientation = Qt::Vertical;
    option.minimum = 0;
    option.maximum = 100;
    option.pageStep = 100;
    option.sliderPosition = 0;
    const QStyle* style = bar.style();
    QVERIFY(style->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarSubLine, &bar).isEmpty());
    QVERIFY(style->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarAddLine, &bar).isEmpty());
    QCOMPARE(style->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarGroove, &bar), bar.rect());
    // Half the range shown: the handle half the bar long, from its top end, the full width of its place
    const QRect handle = style->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarSlider, &bar);
    QCOMPARE(handle, QRect(0, 0, 18, 100));
    QCOMPARE(style->hitTestComplexControl(QStyle::CC_ScrollBar, &option, QPoint(9, 50), &bar),
             QStyle::SC_ScrollBarSlider);
    QCOMPARE(style->hitTestComplexControl(QStyle::CC_ScrollBar, &option, QPoint(9, 150), &bar),
             QStyle::SC_ScrollBarAddPage);
    // Drawn: the groove's colour at the sides beside the handle, the handle's in its middle
    const QImage image = bar.grab().toImage();
    const qreal ratio = bar.devicePixelRatioF();
    const auto pixel = [&](int x, int y) { return image.pixelColor(QPointF(QPoint(x, y) * ratio).toPoint()); };
    QCOMPARE(pixel(1, 50), themeColour(ThemeColour::ScrollbarGroove));
    QCOMPARE(pixel(16, 50), themeColour(ThemeColour::ScrollbarGroove));
    QCOMPARE(pixel(9, 50), themeColour(ThemeColour::ScrollbarHandle));
    QCOMPARE(pixel(9, 150), themeColour(ThemeColour::ScrollbarGroove));
    // The end corners rounded: the very corner is not the groove's colour
    QVERIFY(pixel(0, 0) != themeColour(ThemeColour::ScrollbarGroove));
}

QTEST_MAIN(TestSettingsWindow)
#include "test_settings_window.moc"
