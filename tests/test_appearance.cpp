#include "ui/settings/appearance.h"
#include "ui/settings/theme.h"

#include <QApplication>
#include <QFontInfo>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_appearance.cpp 1.0.28

// --- Version history ----------------------------------------------------
// v1.0.28: Initial release: the theme, --dark and --light, the stored value, the program's fonts

using namespace chrono_disk_map;

class TestAppearance : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void dark_and_light_are_taken_from_the_arguments_and_the_last_wins();
    void the_theme_options_are_no_commands();
    void a_first_start_follows_the_system();
    void a_theme_asked_for_is_shown_but_not_stored();
    void saving_stores_light_dark_or_system();
    void the_palette_comes_from_the_named_colours_in_both_themes();
    void menus_have_the_menu_colour();
    void the_program_font_is_noto_sans_10pt();
    void the_monospaced_font_is_noto_sans_mono();

private:
    QTemporaryDir m_folder;
};

void TestAppearance::initTestCase()
{
    QVERIFY(m_folder.isValid());
    useProgramFont();
}

void TestAppearance::dark_and_light_are_taken_from_the_arguments_and_the_last_wins()
{
    QCOMPARE(themeAsked({}), std::nullopt);
    QCOMPARE(themeAsked({QStringLiteral("scan"), QStringLiteral("/data")}), std::nullopt);
    QCOMPARE(themeAsked({QStringLiteral("--dark")}), Theme::Dark);
    QCOMPARE(themeAsked({QStringLiteral("--light")}), Theme::Light);
    QCOMPARE(themeAsked({QStringLiteral("--light"), QStringLiteral("--dark")}), Theme::Dark);
}

void TestAppearance::the_theme_options_are_no_commands()
{
    const QStringList left = withoutThemeOptions(
        {QStringLiteral("--dark"), QStringLiteral("scan"), QStringLiteral("/data"), QStringLiteral("--light")});
    QCOMPARE(left, QStringList({QStringLiteral("scan"), QStringLiteral("/data")}));
}

void TestAppearance::a_first_start_follows_the_system()
{
    QSettings store(m_folder.filePath(QStringLiteral("first.conf")), QSettings::IniFormat);
    Appearance appearance(store);
    QCOMPARE(appearance.theme(), Theme::System);
}

void TestAppearance::a_theme_asked_for_is_shown_but_not_stored()
{
    QSettings store(m_folder.filePath(QStringLiteral("asked.conf")), QSettings::IniFormat);
    store.setValue(QStringLiteral("appearance/theme"), QStringLiteral("light"));
    Appearance appearance(store, Theme::Dark);
    QCOMPARE(appearance.theme(), Theme::Dark);
    QVERIFY(usesDarkColours());
    QCOMPARE(store.value(QStringLiteral("appearance/theme")).toString(), QStringLiteral("light"));
}

void TestAppearance::saving_stores_light_dark_or_system()
{
    QSettings store(m_folder.filePath(QStringLiteral("saved.conf")), QSettings::IniFormat);
    Appearance appearance(store);
    appearance.setTheme(Theme::Dark);
    appearance.save();
    QCOMPARE(store.value(QStringLiteral("appearance/theme")).toString(), QStringLiteral("dark"));
    appearance.setTheme(Theme::Light);
    appearance.save();
    QCOMPARE(store.value(QStringLiteral("appearance/theme")).toString(), QStringLiteral("light"));
    appearance.setTheme(Theme::System);
    appearance.save();
    QCOMPARE(store.value(QStringLiteral("appearance/theme")).toString(), QStringLiteral("system"));
}

void TestAppearance::the_palette_comes_from_the_named_colours_in_both_themes()
{
    QSettings store(m_folder.filePath(QStringLiteral("palette.conf")), QSettings::IniFormat);
    Appearance appearance(store, Theme::Dark);
    QCOMPARE(QApplication::palette().color(QPalette::Window), themeColour(ThemeColour::Window, true));
    QCOMPARE(QApplication::palette().color(QPalette::Highlight), themeColour(ThemeColour::Highlight, true));
    appearance.setTheme(Theme::Light);
    QVERIFY(!usesDarkColours());
    QCOMPARE(QApplication::palette().color(QPalette::Window), themeColour(ThemeColour::Window, false));
    QCOMPARE(QApplication::palette().color(QPalette::Text), themeColour(ThemeColour::Text, false));
    QVERIFY(themeColour(ThemeColour::Window, true) != themeColour(ThemeColour::Window, false));
}

void TestAppearance::menus_have_the_menu_colour()
{
    QSettings store(m_folder.filePath(QStringLiteral("menus.conf")), QSettings::IniFormat);
    Appearance appearance(store, Theme::Dark);
    QCOMPARE(QApplication::palette("QMenu").color(QPalette::Window), themeColour(ThemeColour::MenuBase, true));
}

void TestAppearance::the_program_font_is_noto_sans_10pt()
{
    const QFont font = QApplication::font();
    QCOMPARE(QFontInfo(font).family(), QStringLiteral("Noto Sans"));
    QCOMPARE(font.pointSizeF(), 10.0);
}

void TestAppearance::the_monospaced_font_is_noto_sans_mono()
{
    QCOMPARE(QFontInfo(monospacedFont()).family(), QStringLiteral("Noto Sans Mono"));
}

QTEST_MAIN(TestAppearance)
#include "test_appearance.moc"
