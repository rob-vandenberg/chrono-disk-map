#include "core/mount_table.h"
#include "ui/start_dialog.h"

#include <QFontMetrics>
#include <QLineEdit>
#include <QListWidget>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_start_dialog.cpp 1.0.39

// --- Version history ----------------------------------------------------
// v1.0.39: The folder item reads "A folder..."
// v1.0.35: The place icons 64 px with 120 px names
// v0.0.7: Initial release: the start dialog of SPECIFICATION.md chapter 3

class TestStartDialog : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void the_partitions_come_first_then_home_and_a_folder();
    void a_click_puts_the_path_in_the_field();
    void the_place_icons_are_64_pixels_with_a_120_pixel_name();
    void start_asks_for_the_scan_and_remembers_the_path();
    void a_path_that_cannot_be_scanned_says_why();
};

namespace {
const QByteArray sampleTable = "22 1 8:1 / / rw - ext4 /dev/sda1 rw\n"
                               "26 22 8:17 / /mnt/data rw - ext4 /dev/sdb1 rw\n"
                               "27 22 0:30 / /tmp rw - tmpfs tmpfs rw\n";
}

void TestStartDialog::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QSettings().remove(QStringLiteral("StartDialog/lastPath"));
}

void TestStartDialog::the_partitions_come_first_then_home_and_a_folder()
{
    StartDialog dialog(MountTable::fromMountInfo(sampleTable));
    QListWidget* places = dialog.placeList();
    QStringList texts;
    for (int row = 0; row < places->count(); ++row)
        texts << places->item(row)->text();
    QCOMPARE(texts.size(), 4);
    QVERIFY(texts[0].endsWith(QStringLiteral("(/)")));
    QVERIFY(texts[1].endsWith(QStringLiteral("(/mnt/data)")));
    QCOMPARE(texts[2], QStringLiteral("/home"));
    QCOMPARE(texts[3], QStringLiteral("A folder..."));
}

void TestStartDialog::the_place_icons_are_64_pixels_with_a_120_pixel_name()
{
    StartDialog dialog(MountTable::fromMountInfo(sampleTable));
    QListWidget* places = dialog.placeList();
    QCOMPARE(places->iconSize(), QSize(64, 64));
    QCOMPARE(places->gridSize().width(), 120);
    QVERIFY(places->gridSize().height() > 64 + QFontMetrics(places->font()).height());
    // One line per name: a name too long for 120 pixels ends in "…"
    QVERIFY(!places->wordWrap());
    QCOMPARE(places->textElideMode(), Qt::ElideRight);
}

void TestStartDialog::a_click_puts_the_path_in_the_field()
{
    StartDialog dialog(MountTable::fromMountInfo(sampleTable));
    QListWidget* places = dialog.placeList();
    dialog.show();
    const QRect home = places->visualItemRect(places->item(2));
    QTest::mouseClick(places->viewport(), Qt::LeftButton, {}, home.center());
    QCOMPARE(dialog.pathField()->text(), QStringLiteral("/home"));
}

void TestStartDialog::start_asks_for_the_scan_and_remembers_the_path()
{
    QTemporaryDir place;
    StartDialog dialog(MountTable{});
    QSignalSpy requests(&dialog, &StartDialog::scanRequested);
    dialog.pathField()->setText(place.path() + QStringLiteral("/"));
    dialog.startPath();
    QCOMPARE(requests.count(), 1);
    QCOMPARE(requests.first().first().toString(), place.path());
    StartDialog next(MountTable{});
    QCOMPARE(next.pathField()->text(), place.path());  // the last path, the next time (3.1.5)
}

void TestStartDialog::a_path_that_cannot_be_scanned_says_why()
{
    QTemporaryDir place;
    QVERIFY(whyNotScannable(place.path()).isEmpty());
    QCOMPARE(whyNotScannable(place.filePath(QStringLiteral("missing"))), QStringLiteral("The path does not exist."));
    QFile file(place.filePath(QStringLiteral("file")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();
    QCOMPARE(whyNotScannable(file.fileName()), QStringLiteral("The path is not a folder."));
    QCOMPARE(whyNotScannable(QStringLiteral("  ")), QStringLiteral("No path was given."));
}

QTEST_MAIN(TestStartDialog)
#include "test_start_dialog.moc"
