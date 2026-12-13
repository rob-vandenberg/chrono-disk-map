#include "core/mount_table.h"
#include "core/us_english.h"
#include "ui/app_settings.h"
#include "ui/log_console.h"
#include "ui/main_window.h"
#include "ui/map_widget.h"
#include "ui/settings/appearance.h"
#include "ui/settings/program_scale.h"
#include "ui/start_dialog.h"

#include <QApplication>
#include <QDialog>
#include <QPushButton>
#include <QVBoxLayout>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QToolBar>

// --- Version ------------------------------------------------------------
// test_ui_scaling.cpp 2.0.48

// --- Version history ----------------------------------------------------
// v2.0.48: A button's corners show the window behind it at every scale
// v1.0.30: Initial release: sizes, windows, the map and the stored scale follow the UI scaling

using namespace chrono_disk_map;

class TestUiScaling : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void the_test_screen_is_large_enough_for_200_percent();
    void a_size_at_100_percent_is_scaled_once_and_rounded_once();
    void the_program_font_scales_with_it();
    void a_window_grows_and_shrinks_again_with_the_scale();
    void the_toolbar_icons_and_the_map_scale_too();
    void a_stored_scale_is_shown_and_a_wrong_one_gives_100_percent();
    void a_button_s_corners_show_the_window_behind_it_at_every_scale();

private:
    QTemporaryDir m_folder;
};

void TestUiScaling::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    installUsEnglish();
    useProgramFont();
    QVERIFY(m_folder.isValid());
    QSettings store(m_folder.filePath(QStringLiteral("start.conf")), QSettings::IniFormat);
    Appearance appearance(store);  // the program's style, as at the start
}

void TestUiScaling::cleanup()
{
    setProgramScale(100);
}

void TestUiScaling::the_test_screen_is_large_enough_for_200_percent()
{
    QCOMPARE(QGuiApplication::primaryScreen()->geometry().size(), QSize(1920, 1080));
}

void TestUiScaling::a_size_at_100_percent_is_scaled_once_and_rounded_once()
{
    QCOMPARE(scaledSize(32), 32);
    setProgramScale(50);
    QCOMPARE(scaledSize(32), 16);
    setProgramScale(150);
    QCOMPARE(scaledSize(32), 48);
    setProgramScale(200);
    QCOMPARE(scaledSize(32), 64);
    setProgramScale(203);  // the slider gives multiples of 5 only, 50 to 200
    QCOMPARE(programScale(), 200);
}

void TestUiScaling::the_program_font_scales_with_it()
{
    const qreal atFullSize = QFontInfo(QApplication::font()).pixelSize();
    setProgramScale(200);
    QVERIFY(QFontInfo(QApplication::font()).pixelSize() >= atFullSize * 2 - 1);
    setProgramScale(100);
    QCOMPARE(QFontInfo(QApplication::font()).pixelSize(), atFullSize);
}

void TestUiScaling::a_window_grows_and_shrinks_again_with_the_scale()
{
    StartDialog start{MountTable()};
    start.show();
    QVERIFY(QTest::qWaitForWindowExposed(&start));
    QCOMPARE(start.size(), QSize(520, 350));  // the owner, Q55
    setProgramScale(150);
    QTRY_COMPARE(start.size(), QSize(780, 525));
    setProgramScale(100);
    QTRY_COMPARE(start.size(), QSize(520, 350));
}

void TestUiScaling::the_toolbar_icons_and_the_map_scale_too()
{
    MainWindow window;
    auto* bar = window.findChild<QToolBar*>(QStringLiteral("toolbar"));
    QVERIFY(bar);
    QCOMPARE(bar->iconSize(), QSize(32, 32));
    AppSettings settings;
    MapWidget map(settings);
    QCOMPARE(map.barWidth(), 6);
    setProgramScale(200);
    QCOMPARE(bar->iconSize(), QSize(64, 64));
    QCOMPARE(map.barWidth(), 12);
    setProgramScale(50);
    QCOMPARE(bar->iconSize(), QSize(16, 16));
    QCOMPARE(map.barWidth(), 3);
}

void TestUiScaling::a_stored_scale_is_shown_and_a_wrong_one_gives_100_percent()
{
    QSettings store(m_folder.filePath(QStringLiteral("scale.conf")), QSettings::IniFormat);
    store.setValue(QStringLiteral("appearance/scale"), 150);
    {
        Appearance appearance(store);
        QCOMPARE(appearance.scale(), 150);
        appearance.setScale(125);
        appearance.save();
    }
    QCOMPARE(store.value(QStringLiteral("appearance/scale")).toInt(), 125);
    store.setValue(QStringLiteral("appearance/scale"), QStringLiteral("big"));
    Appearance appearance(store);
    QCOMPARE(appearance.scale(), 100);
}

void TestUiScaling::a_button_s_corners_show_the_window_behind_it_at_every_scale()
{
    // Above 100% the rounded outline lay a pixel outside the button, and each corner showed a light dot (the owner)
    QDialog window;
    auto* layout = new QVBoxLayout(&window);
    auto* button = new QPushButton(QStringLiteral("Cancel"));
    layout->addWidget(button);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    for (const int scale : {75, 100, 125, 150, 200}) {
        setProgramScale(scale);
        QCoreApplication::processEvents();
        const QImage shot = window.grab().toImage();
        const qreal ratio = shot.devicePixelRatio();
        const QColor behind = window.palette().color(QPalette::Window);
        const QRect place(QPointF(button->pos() * ratio).toPoint(), (QSizeF(button->size()) * ratio).toSize());
        for (const QPoint corner : {place.topLeft(), place.topRight(), place.bottomLeft(), place.bottomRight()})
            QVERIFY2(shot.pixelColor(corner) == behind,
                     qPrintable(QStringLiteral("%1%: %2").arg(scale).arg(shot.pixelColor(corner).name())));
    }
}

QTEST_MAIN(TestUiScaling)
#include "test_ui_scaling.moc"
