#include "ui/settings/appearance.h"
#include "ui/settings/theme.h"

#include <QApplication>
#include <QDir>
#include <QFontDatabase>
#include <QFontInfo>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_appearance.cpp 2.0.47

// --- Version history ----------------------------------------------------
// v2.0.47: The language of a first start, a stored language the program does not have, the Japanese font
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
    void the_first_start_takes_the_computer_s_language_when_the_program_has_it();
    void the_first_start_stores_its_language_and_a_later_start_keeps_it();
    void a_stored_language_the_program_does_not_have_shows_us_english();
    void the_japanese_font_files_hold_noto_sans_jp();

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

void TestAppearance::the_first_start_takes_the_computer_s_language_when_the_program_has_it()
{
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("nl_BE")), QStringLiteral("nl"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("de_DE")), QStringLiteral("de"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("en_GB")), QStringLiteral("en_GB"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("en_AU")), QStringLiteral("en_US"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("pt_PT")), QStringLiteral("pt_PT"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("pt_BR")), QStringLiteral("en_US"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("ja_JP")), QStringLiteral("ja"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("nb_NO")), QStringLiteral("nb"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("no_NO")), QStringLiteral("nb"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("xx")), QStringLiteral("en_US"));
    QCOMPARE(Appearance::defaultLanguage(QStringLiteral("C")), QStringLiteral("en_US"));
    QCOMPARE(Appearance::languages().size(), 13);
}

void TestAppearance::the_first_start_stores_its_language_and_a_later_start_keeps_it()
{
    // The tests run with the computer's language set to US English (tests/CMakeLists.txt)
    QSettings store(m_folder.filePath(QStringLiteral("language.conf")), QSettings::IniFormat);
    {
        Appearance appearance(store);
        QCOMPARE(appearance.language(), QStringLiteral("en_US"));
        QCOMPARE(store.value(QStringLiteral("appearance/language")).toString(), QStringLiteral("en_US"));
    }
    store.setValue(QStringLiteral("appearance/language"), QStringLiteral("sv"));
    Appearance appearance(store);
    QCOMPARE(appearance.language(), QStringLiteral("sv"));
    appearance.setLanguage(QStringLiteral("en_US"));
}

void TestAppearance::a_stored_language_the_program_does_not_have_shows_us_english()
{
    QSettings store(m_folder.filePath(QStringLiteral("unknown.conf")), QSettings::IniFormat);
    store.setValue(QStringLiteral("appearance/language"), QStringLiteral("tlh"));
    Appearance appearance(store);
    QCOMPARE(appearance.language(), QStringLiteral("en_US"));
}

void TestAppearance::the_japanese_font_files_hold_noto_sans_jp()
{
    // The files the package puts in fonts/ beside the program, read on a computer without a Japanese font
    const QDir fonts(QStringLiteral(CHRONO_DISK_MAP_FONTS));
    for (const char* file : {"NotoSansJP-Regular.otf", "NotoSansJP-Bold.otf"}) {
        const int id = QFontDatabase::addApplicationFont(fonts.filePath(QLatin1String(file)));
        QVERIFY2(id >= 0, file);
        QVERIFY(QFontDatabase::applicationFontFamilies(id).contains(QStringLiteral("Noto Sans JP")));
    }
    QVERIFY(QFontDatabase::writingSystems(QStringLiteral("Noto Sans JP")).contains(QFontDatabase::Japanese));
}

QTEST_MAIN(TestAppearance)
#include "test_appearance.moc"
