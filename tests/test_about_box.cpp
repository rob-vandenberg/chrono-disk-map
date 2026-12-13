#include "core/us_english.h"
#include "core/version.h"
#include "ui/about_box.h"
#include "ui/app_settings.h"
#include "ui/main_window.h"
#include "ui/updater.h"
#include "ui/view_manager.h"
#include "ui/settings/appearance.h"
#include "ui/settings/program_scale.h"

#include <QAction>
#include <QMenu>
#include <QMenuBar>
#include <QStandardPaths>

#include <QImage>
#include <QFile>
#include <QScrollBar>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_about_box.cpp 2.0.53

// --- Version history ----------------------------------------------------
// v2.0.53: The licence field's border in the frame colour, checked on its top edge beside the rounded corner
// v2.0.51: The licence's scroll bar has no border: its edge is the 2 pixel margin
// v1.0.42: The About box keeps its size at 100% and its place
// v1.0.34: Initial release, from Chrono IP Scanner's test_about.cpp 1.5.131: the About window through Help > About

using namespace chrono_disk_map;

namespace {

// Where a part of the About box starts and ends, from the top of the box.
int topIn(const QWidget* box, const QWidget* part) { return part->mapTo(box, QPoint(0, 0)).y(); }
int bottomIn(const QWidget* box, const QWidget* part) { return topIn(box, part) + part->height(); }

// The last row of a label that shows anything, from the top of the box: where the eye sees its text end.
int lastVisibleRowIn(const QWidget* box, QLabel* label)
{
    QImage image(label->size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    label->render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
    for (int row = image.height() - 1; row >= 0; --row) {
        for (int column = 0; column < image.width(); ++column) {
            if (qAlpha(image.pixel(column, row)) != 0) {
                return topIn(box, label) + row;
            }
        }
    }
    return -1;
}

int leftIn(const QWidget* box, const QWidget* part) { return part->mapTo(box, QPoint(0, 0)).x(); }
int rightIn(const QWidget* box, const QWidget* part) { return leftIn(box, part) + part->width(); }

template<typename Part>
Part* partOf(const AboutBox* about, const char* name)
{
    return about->findChild<Part*>(QString::fromLatin1(name));
}

// Every measure of APPLICATION-REQUIREMENTS.md section 6.1, in pixels at 100%, scaled.
void verifyMeasures(const AboutBox* about)
{
    const auto* icon = partOf<QLabel>(about, "aboutIcon");
    const auto* name = partOf<QLabel>(about, "aboutName");
    const auto* copyright = partOf<QLabel>(about, "aboutCopyright");
    auto* link = partOf<QLabel>(about, "aboutLink");
    const auto* licence = partOf<QPlainTextEdit>(about, "aboutLicence");
    const auto* scrollBar = partOf<QScrollBar>(about, "aboutScrollBar");
    const auto* check = partOf<QPushButton>(about, "aboutCheck");
    const auto* close = partOf<QPushButton>(about, "aboutClose");
    const auto* answer = partOf<QLabel>(about, "aboutAnswer");
    QVERIFY(icon && name && copyright && link && licence && scrollBar && check && close && answer);
    const int margin = scaledSize(18);
    // 18 around; the icon 80 x 80 in the top-left corner.
    QCOMPARE(leftIn(about, icon), margin);
    QCOMPARE(topIn(about, icon), margin);
    QCOMPARE(icon->size(), QSize(scaledSize(80), scaledSize(80)));
    QCOMPARE(icon->pixmap().deviceIndependentSize().toSize(), icon->size());
    // The lines 18 after the icon: the name's top at the icon's top, the link's underline on its last row, the
    // copyright centred between them.
    for (const QLabel* line : {name, copyright, static_cast<const QLabel*>(link)}) {
        QCOMPARE(leftIn(about, line) - rightIn(about, icon), scaledSize(18));
    }
    QCOMPARE(topIn(about, name), topIn(about, icon));
    QCOMPARE(lastVisibleRowIn(about, link), bottomIn(about, icon) - 1);
    const double nameMiddle = (topIn(about, name) + bottomIn(about, name)) / 2.0;
    const double linkMiddle = (topIn(about, link) + bottomIn(about, link)) / 2.0;
    const double copyrightMiddle = (topIn(about, copyright) + bottomIn(about, copyright)) / 2.0;
    QVERIFY(qAbs(copyrightMiddle - (nameMiddle + linkMiddle) / 2.0) <= 1.0);
    QVERIFY(bottomIn(about, name) <= topIn(about, copyright));
    // The licence field 18 below the icon; its scroll bar 6 beside it, 18 wide, as high, 18 from the right edge.
    QCOMPARE(topIn(about, licence) - bottomIn(about, icon), scaledSize(18));
    QCOMPARE(leftIn(about, licence), margin);
    QCOMPARE(leftIn(about, scrollBar) - rightIn(about, licence), scaledSize(6));
    QCOMPARE(scrollBar->width(), scaledSize(18));
    QCOMPARE(topIn(about, scrollBar), topIn(about, licence));
    QCOMPARE(scrollBar->height(), licence->height());
    QVERIFY(scrollBar->isVisible());
    QCOMPARE(about->width() - rightIn(about, scrollBar), margin);
    // 12 between the border and the text on all four sides.
    const QRect text = licence->viewport()->geometry();
    const int inside = scaledSize(1) + scaledSize(12);
    QCOMPARE(text.left(), inside);
    QCOMPARE(text.top(), inside);
    QCOMPARE(licence->width() - (text.right() + 1), inside);
    QCOMPARE(licence->height() - (text.bottom() + 1), inside);
    // The buttons 24 below the field, in the bottom corners: 150 and 100 wide, 36 high; the answer 16 after the
    // check button, 320 wide.
    QCOMPARE(topIn(about, check) - bottomIn(about, licence), scaledSize(24));
    QCOMPARE(check->size(), QSize(scaledSize(150), scaledSize(36)));
    QCOMPARE(close->size(), QSize(scaledSize(100), scaledSize(36)));
    QCOMPARE(leftIn(about, check), margin);
    QCOMPARE(about->width() - rightIn(about, close), margin);
    QCOMPARE(about->height() - bottomIn(about, check), margin);
    QCOMPARE(about->height() - bottomIn(about, close), margin);
    QCOMPARE(leftIn(about, answer) - rightIn(about, check), scaledSize(16));
    QCOMPARE(answer->width(), scaledSize(320));
    QVERIFY(answer->wordWrap());
    QVERIFY(close->isDefault());
}

// The colour of one pixel of the box as it is drawn.
QColor pixelOf(AboutBox* about, QPoint place)
{
    return about->grab().toImage().pixelColor(place * about->devicePixelRatioF());
}

void verifyColors(AboutBox* about, bool dark)
{
    const auto* licence = partOf<QPlainTextEdit>(about, "aboutLicence");
    const auto* scrollBar = partOf<QScrollBar>(about, "aboutScrollBar");
    QVERIFY(licence && scrollBar);
    const QPoint field = licence->mapTo(about, QPoint(0, 0));
    QCOMPARE(pixelOf(about, QPoint(2, 2)), QColor(dark ? "#202326" : "#eff0f1"));
    QCOMPARE(pixelOf(about, field + QPoint(scaledSize(12), 0)), QColor(dark ? "#303336" : "#c6c8ca"));
    QCOMPARE(pixelOf(about, field + QPoint(scaledSize(1) + 2, scaledSize(1) + 2)), QColor(dark ? "#1a1c1f" : "#ffffff"));
    // The scroll bar has no border: its edge is the 2 pixel margin, in the window's colour; inside it the groove
    QCOMPARE(pixelOf(about, scrollBar->mapTo(about, QPoint(0, scrollBar->height() / 2))),
             QColor(dark ? "#202326" : "#eff0f1"));
    QCOMPARE(about->palette().color(QPalette::WindowText), QColor(dark ? "#fcfcfc" : "#232629"));
    QCOMPARE(about->palette().color(QPalette::Link), QColor(dark ? "#1d99f3" : "#2980b9"));
    QCOMPARE(about->palette().color(QPalette::Highlight), QColor("#3daee9"));
    QCOMPARE(about->palette().color(QPalette::HighlightedText), QColor(dark ? "#fcfcfc" : "#ffffff"));
    // The buttons' gradient: the top colour just inside the border, the bottom one just above it.
    const auto* close = partOf<QPushButton>(about, "aboutClose");
    const QPoint button = close->mapTo(about, QPoint(close->width() / 2, 0));
    QCOMPARE(pixelOf(about, button), QColor(dark ? "#505357" : "#b8babc"));
    const QColor top = pixelOf(about, button + QPoint(0, scaledSize(1)));
    const QColor bottom = pixelOf(about, button + QPoint(0, close->height() - scaledSize(1) - 1));
    const QColor wantedTop(dark ? "#3d4044" : "#fcfcfc");
    const QColor wantedBottom(dark ? "#34373a" : "#f0f0f1");
    QVERIFY2(qAbs(top.red() - wantedTop.red()) <= 2 && qAbs(bottom.red() - wantedBottom.red()) <= 2,
             qPrintable(QStringLiteral("top %1, bottom %2").arg(top.name(), bottom.name())));
}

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
    AboutBox* showAbout()
    {
        window.aboutAction->trigger();
        return window.findChild<AboutBox*>();
    }
    QSettings settings;
    AppSettings map;
    MainWindow window;
    ViewManager views;
    Updater updater;
};

} // namespace

class TestAbout : public QObject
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

    void a_copy_not_from_a_package_says_so_in_the_about_box()
    {
        QTemporaryDir folder;
        Program program(folder.path());
        // The test program does not run from the package's folder, so no request goes to GitHub.
        program.updater.setInstallKindForTests(InstallKind::None);
        AboutBox* about = program.showAbout();
        about->checkButton()->click();
        QCOMPARE(program.updater.state(), Updater::State::NotInstalled);
        QVERIFY(about->answerLabel()->text().contains(QStringLiteral("not installed from a package")));
        QVERIFY(about->checkButton()->isEnabled());
        about->accept();
    }

    void the_about_box_has_the_measures_of_section_6()
    {
        QTemporaryDir folder;
        Program program(folder.path());
        AboutBox* about = program.showAbout();
        QVERIFY(QTest::qWaitForWindowExposed(about));
        // 640 x 480 at first, and never smaller.
        QCOMPARE(about->size(), QSize(640, 480));
        QCOMPARE(about->minimumSize(), QSize(640, 480));
        verifyMeasures(about);
        if (QTest::currentTestFailed()) {
            return;
        }
        // A larger window gives all the extra room to the licence field.
        const QSize field = about->findChild<QPlainTextEdit*>()->size();
        about->resize(about->width() + 100, about->height() + 80);
        QTRY_COMPARE(about->findChild<QPlainTextEdit*>()->size(), field + QSize(100, 80));
        verifyMeasures(about);
        if (QTest::currentTestFailed()) {
            return;
        }
        // Also after a change of the scale while the box is open.
        const auto scaleBack = qScopeGuard([scaleBefore = programScale()] { setProgramScale(scaleBefore); });
        setProgramScale(150);
        QCoreApplication::processEvents();
        QCoreApplication::processEvents();
        verifyMeasures(about);
        about->accept();
    }

    void the_font_is_11_points_and_the_name_14_times_that()
    {
        QTemporaryDir folder;
        Program program(folder.path());
        AboutBox* about = program.showAbout();
        QFont font = programFontAtFullSize();
        font.setPointSizeF(11);
        QCOMPARE(QFontInfo(about->font()).pixelSize(), QFontInfo(scaledFont(font)).pixelSize());
        const auto* name = about->findChild<QLabel*>(QStringLiteral("aboutName"));
        QVERIFY(name->font().bold());
        QCOMPARE(name->font().pointSizeF(), about->font().pointSizeF() * 1.4);
        about->accept();
    }

    void the_colors_of_both_themes_follow_a_change_of_theme()
    {
        QTemporaryDir folder;
        Appearance& appearance = Program::appearance();
        const auto themeBack = qScopeGuard([&appearance] { appearance.setTheme(Theme::Light); });
        appearance.setTheme(Theme::Dark);
        Program program(folder.path());
        AboutBox* about = program.showAbout();
        QVERIFY(QTest::qWaitForWindowExposed(about));
        verifyColors(about, true);
        if (QTest::currentTestFailed()) {
            return;
        }
        appearance.setTheme(Theme::Light);
        QCoreApplication::processEvents();
        verifyColors(about, false);
        about->accept();
    }

    void the_keyboard_scrolls_the_licence_and_escape_closes()
    {
        QTemporaryDir folder;
        Program program(folder.path());
        AboutBox* about = program.showAbout();
        QVERIFY(QTest::qWaitForWindowActive(about));
        auto* licence = about->findChild<QPlainTextEdit*>(QStringLiteral("aboutLicence"));
        const auto* scrollBar = about->findChild<QScrollBar*>(QStringLiteral("aboutScrollBar"));
        QTRY_COMPARE(QApplication::focusWidget(), licence);
        QVERIFY(scrollBar->maximum() > 0);
        QCOMPARE(scrollBar->value(), 0);
        QTest::keyClick(licence, Qt::Key_Down);
        QCOMPARE(scrollBar->value(), 1);
        QTest::keyClick(licence, Qt::Key_Up);
        QCOMPARE(scrollBar->value(), 0);
        QTest::keyClick(licence, Qt::Key_PageDown);
        QCOMPARE(scrollBar->value(), licence->verticalScrollBar()->pageStep());
        QCOMPARE(scrollBar->pageStep(), licence->verticalScrollBar()->pageStep());
        QTest::keyClick(licence, Qt::Key_PageUp);
        QCOMPARE(scrollBar->value(), 0);
        QTest::keyClick(licence, Qt::Key_End);
        QCOMPARE(scrollBar->value(), scrollBar->maximum());
        QTest::keyClick(licence, Qt::Key_Home);
        QCOMPARE(scrollBar->value(), 0);
        // The scroll bar beside the text scrolls it too.
        const_cast<QScrollBar*>(scrollBar)->triggerAction(QAbstractSlider::SliderPageStepAdd);
        QCOMPARE(licence->verticalScrollBar()->value(), scrollBar->value());
        QVERIFY(scrollBar->value() > 0);
        QTest::keyClick(licence, Qt::Key_Escape);
        QTRY_VERIFY(!about->isVisible());
    }

    void the_box_shows_only_the_licence_file()
    {
        QTemporaryDir folder;
        Program program(folder.path());
        AboutBox* about = program.showAbout();
        QFile file(QStringLiteral(":/LICENSE"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QString wanted = QString::fromUtf8(file.readAll());
        QCOMPARE(about->findChild<QPlainTextEdit*>()->toPlainText(), wanted);
        QVERIFY(wanted.startsWith(QStringLiteral("                    GNU AFFERO GENERAL PUBLIC LICENSE")));
        // No hard wrap inside a sentence: the first sentence of the preamble is one line.
        QVERIFY(wanted.contains(QStringLiteral(
            "  The GNU Affero General Public License is a free, copyleft license for software and other kinds of works, "
            "specifically designed to ensure cooperation with the community in the case of network server software.\n")));
        about->accept();
    }

    void f1_opens_one_about_box_that_is_a_window()
    {
        QTemporaryDir folder;
        Program program(folder.path());
        QCOMPARE(program.window.aboutAction->shortcut(), QKeySequence(Qt::Key_F1));
        AboutBox* about = program.showAbout();
        QCOMPARE(program.showAbout(), about);
        QVERIFY(QTest::qWaitForWindowExposed(about));
        QCOMPARE(about->windowTitle(), QStringLiteral("About Chrono Disk Map"));
        // A window: it can be resized, unlike a dialog box.
        QVERIFY(about->minimumSize() != about->maximumSize());
        QVERIFY(about->windowFlags() & Qt::WindowMaximizeButtonHint);
        QStringList texts;
        for (const QLabel* label : about->findChildren<QLabel*>()) {
            texts.append(label->text());
        }
        QVERIFY(texts.contains(QStringLiteral("Chrono Disk Map %1").arg(programVersion())));
        QVERIFY(texts.contains(QStringLiteral("Copyright © 2026 Rob Vandenberg")));
        QVERIFY(texts.join(QLatin1Char(' ')).contains(QStringLiteral("github.com/rob-vandenberg/chrono-disk-map")));
        QVERIFY(about->licenceText().contains(QStringLiteral("GNU AFFERO GENERAL PUBLIC LICENSE")));
        QStringList buttons;
        for (const QPushButton* button : about->findChildren<QPushButton*>()) {
            buttons.append(button->text());
        }
        QCOMPARE(buttons, QStringList({"Check for Update", "Close"}));
        about->move(40, 50);
        about->resize(760, 560);
        QTRY_COMPARE(about->size(), QSize(760, 560));
        about->accept();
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

QTEST_MAIN(TestAbout)
#include "test_about_box.moc"
