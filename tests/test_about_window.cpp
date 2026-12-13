#include "c_about_box.h"
#include "core/us_english.h"
#include "core/version.h"
#include "ui/app_settings.h"
#include "ui/main_window.h"
#include "ui/updater.h"
#include "ui/view_manager.h"
#include "ui/settings/appearance.h"
#include "ui/settings/program_scale.h"
#include <QAction>
#include <QFrame>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScopeGuard>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_about_window.cpp 2.0.54

// --- Version history ----------------------------------------------------
// v2.0.54: Initial release: the program's About window is the shared CAboutBox (application-requirements.md 16)

using namespace chrono_disk_map;

namespace {

// The main window with what main() gives it, and Help > About opened
struct Program
{
    explicit Program(const QString& folder)
        : settings(folder + QStringLiteral("/test.conf"), QSettings::IniFormat)
        , views(&window, map)
        , updater(settings)
    {
        views.setAppearance(&settings, &appearance());
        views.setUpdater(&updater);
    }
    static Appearance& appearance()
    {
        static QTemporaryDir place;
        static QSettings themeStore(place.filePath(QStringLiteral("theme.conf")), QSettings::IniFormat);
        static Appearance shared(themeStore, Theme::Light);
        return shared;
    }
    CAboutBox* showAbout()
    {
        window.aboutAction->trigger();
        return window.findChild<CAboutBox*>();
    }
    QSettings settings;
    AppSettings map;
    MainWindow window;
    ViewManager views;
    Updater updater;
};

QPushButton* buttonOf(const CAboutBox* about, const QString& text)
{
    for (QPushButton* button : about->findChildren<QPushButton*>()) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

// The colour of the licence field's border, on its top edge away from the rounded corner.
QColor borderOf(CAboutBox* about)
{
    const auto* text = about->findChild<QPlainTextEdit*>();
    const QWidget* field = text->parentWidget();
    const QPoint place = field->mapTo(about, QPoint(scaledSize(12), 0));
    return about->grab().toImage().pixelColor(place * about->devicePixelRatioF());
}

} // namespace

class TestAboutWindow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        installUsEnglish();
        useProgramFont();
        Program::appearance();
    }

    void f1_opens_one_about_window_with_the_program_s_own_data()
    {
        QTemporaryDir folder;
        Program program(folder.path());
        QCOMPARE(program.window.aboutAction->shortcut(), QKeySequence(Qt::Key_F1));
        CAboutBox* about = program.showAbout();
        QVERIFY(about);
        QCOMPARE(program.showAbout(), about);
        QVERIFY(QTest::qWaitForWindowExposed(about));
        QCOMPARE(about->windowTitle(), QStringLiteral("About Chrono Disk Map"));
        QStringList texts;
        for (const QLabel* label : about->findChildren<QLabel*>()) {
            texts.append(label->text());
        }
        QVERIFY(texts.contains(QStringLiteral("Chrono Disk Map %1").arg(programVersion())));
        QVERIFY(texts.contains(QStringLiteral("Copyright © 2026 Rob Vandenberg")));
        QVERIFY(texts.join(QLatin1Char(' ')).contains(QStringLiteral("github.com/rob-vandenberg/chrono-disk-map")));
        // The project's own LICENSE, as this copy runs from its source
        const QString licence = about->findChild<QPlainTextEdit*>()->toPlainText();
        QVERIFY(licence.contains(QStringLiteral("GNU AFFERO GENERAL PUBLIC LICENSE")));
        QVERIFY(buttonOf(about, QStringLiteral("Check for Update")));
        QVERIFY(buttonOf(about, QStringLiteral("Close")));
        about->close();
    }

    void the_licence_border_has_the_frame_colour_of_both_themes()
    {
        QTemporaryDir folder;
        Appearance& appearance = Program::appearance();
        const auto themeBack = qScopeGuard([&appearance] { appearance.setTheme(Theme::Light); });
        appearance.setTheme(Theme::Dark);
        Program program(folder.path());
        CAboutBox* about = program.showAbout();
        QVERIFY(QTest::qWaitForWindowExposed(about));
        QCOMPARE(borderOf(about), QColor("#303336"));
        appearance.setTheme(Theme::Light);
        QCoreApplication::processEvents();
        QCOMPARE(borderOf(about), QColor("#c6c8ca"));
        about->close();
    }

    void a_copy_not_from_a_package_says_so_in_the_about_window()
    {
        QTemporaryDir folder;
        Program program(folder.path());
        // The test program does not run from the package's folder, so no request goes to GitHub.
        program.updater.setInstallKindForTests(InstallKind::None);
        CAboutBox* about = program.showAbout();
        buttonOf(about, QStringLiteral("Check for Update"))->click();
        QCOMPARE(program.updater.state(), Updater::State::NotInstalled);
        QStringList texts;
        for (const QLabel* label : about->findChildren<QLabel*>()) {
            texts.append(label->text());
        }
        QVERIFY(texts.join(QLatin1Char(' ')).contains(QStringLiteral("not installed from a package")));
        about->close();
    }

    void the_about_window_keeps_its_place()
    {
        QTemporaryDir folder;
        Program program(folder.path());
        CAboutBox* about = program.showAbout();
        QVERIFY(QTest::qWaitForWindowExposed(about));
        about->move(40, 50);
        about->close();
        // Kept between runs: the place, and the size only once the person resized the window, never one the program
        // set (application-requirements.md 2.3)
        QSettings kept;
        QVERIFY(kept.contains(QStringLiteral("about/position")));
        QVERIFY(!kept.contains(QStringLiteral("about/size-at-full-scale")));
        kept.remove(QStringLiteral("about"));
    }

    void the_help_menu_holds_support_website_and_about_only()
    {
        QTemporaryDir folder;
        Program program(folder.path());
        QMenu* help = program.window.menuBar()->actions().last()->menu();
        QVERIFY(help);
        QStringList items;
        for (const QAction* action : help->actions())
            items << action->text();
        QCOMPARE(items, QStringList({QStringLiteral("Support website"), QStringLiteral("About")}));
    }
};

QTEST_MAIN(TestAboutWindow)
#include "test_about_window.moc"
