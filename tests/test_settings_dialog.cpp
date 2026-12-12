#include "core/scanner.h"
#include "ui/app_settings.h"
#include "ui/main_window.h"
#include "ui/map_widget.h"
#include "ui/settings_dialog.h"
#include "ui/view_manager.h"
#include "ui/view_window.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFile>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QSlider>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QToolButton>

// --- Version ------------------------------------------------------------
// test_settings_dialog.cpp 0.3.23

// --- Version history ----------------------------------------------------
// v0.3.23: "Popup log console on event" is gone
// v0.2.20: Initial release

// Edit > Configure (SPECIFICATION.md chapter 14): the five tabs, OK and Cancel, the file classes, kept between runs
class TestSettingsDialog : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void the_dialog_shows_the_settings_and_hands_back_its_changes();
    void file_classes_are_added_changed_and_deleted();
    void ok_reaches_the_open_views_and_is_kept_and_cancel_forgets();

private:
    static void answerDialog(bool ok, const std::function<void(SettingsDialog*)>& change);
};

void TestSettingsDialog::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);  // the settings go to a test folder, never the user's
    QSettings().clear();
}

void TestSettingsDialog::answerDialog(bool ok, const std::function<void(SettingsDialog*)>& change)
{
    QTimer::singleShot(0, [ok, change] {
        auto* dialog = qobject_cast<SettingsDialog*>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        change(dialog);
        auto* buttons = dialog->findChild<QDialogButtonBox*>();
        buttons->button(ok ? QDialogButtonBox::Ok : QDialogButtonBox::Cancel)->click();
    });
}

void TestSettingsDialog::the_dialog_shows_the_settings_and_hands_back_its_changes()
{
    AppSettings settings;
    settings.levelContrast = 70;
    SettingsDialog dialog(settings);
    QCOMPARE(dialog.windowTitle(), QStringLiteral("Chrono Disk Map Configuration"));
    QCOMPARE(dialog.tabs()->count(), 5);
    QCOMPARE(dialog.tabs()->tabText(0), QStringLiteral("Geometry"));
    QCOMPARE(dialog.tabs()->tabText(4), QStringLiteral("Styles"));
    QCOMPARE(dialog.findChild<QSlider*>(QStringLiteral("levelContrast"))->value(), 70);
    QCOMPARE(dialog.findChild<QSlider*>(QStringLiteral("initialDetailLevel"))->maximum(), 15);
    QVERIFY(dialog.findChild<QCheckBox*>(QStringLiteral("changesDetection"))->isChecked());
    // The log never opens by itself, so its old setting is gone (15.1)
    QVERIFY(!dialog.findChild<QCheckBox*>(QStringLiteral("popupLogConsole")));
    QVERIFY(dialog.findChild<QCheckBox*>(QStringLiteral("logScanWarnings")));
    // Unchanged, it hands back what it got
    QCOMPARE(dialog.settings().levelContrast, 70);
    QCOMPARE(dialog.settings().fileClasses.size(), settings.fileClasses.size());
    dialog.findChild<QSlider*>(QStringLiteral("elementFontSize"))->setValue(80);
    dialog.findChild<QCheckBox*>(QStringLiteral("dropShadow"))->setChecked(false);
    const AppSettings changed = dialog.settings();
    QCOMPARE(changed.elementFontSize, 80);
    QVERIFY(!changed.dropShadow);
    QCOMPARE(changed.borderContrast, settings.borderContrast);
}

void TestSettingsDialog::file_classes_are_added_changed_and_deleted()
{
    AppSettings settings;
    SettingsDialog dialog(settings);
    auto* list = dialog.findChild<QListWidget*>(QStringLiteral("fileClasses"));
    const int before = list->count();
    QVERIFY(before > 0);
    dialog.findChild<QToolButton*>(QStringLiteral("addClass"))->click();
    QCOMPARE(list->count(), before + 1);
    QCOMPARE(list->currentRow(), before);
    auto* description = dialog.findChild<QLineEdit*>(QStringLiteral("classDescription"));
    auto* extensions = dialog.findChild<QLineEdit*>(QStringLiteral("classExtensions"));
    description->setText(QStringLiteral("Disk images"));
    emit description->textEdited(description->text());
    extensions->setText(QStringLiteral(".ISO; img;*.dmg;;"));
    emit extensions->textEdited(extensions->text());
    QCOMPARE(list->item(before)->text(), QStringLiteral("Disk images"));
    const FileClass added = dialog.settings().fileClasses.last();
    QCOMPARE(added.description, QStringLiteral("Disk images"));
    QCOMPARE(added.extensions, (QStringList{QStringLiteral("iso"), QStringLiteral("img"), QStringLiteral("dmg")}));
    // Deleting the first class leaves the others
    list->setCurrentRow(0);
    const QString second = list->item(1)->text();
    dialog.findChild<QToolButton*>(QStringLiteral("deleteClass"))->click();
    QCOMPARE(list->count(), before);
    QCOMPARE(dialog.settings().fileClasses.first().description, second);
}

void TestSettingsDialog::ok_reaches_the_open_views_and_is_kept_and_cancel_forgets()
{
    QTemporaryDir place;
    QFile picture(place.filePath(QStringLiteral("photo.jpg")));
    QVERIFY(picture.open(QIODevice::WriteOnly));
    picture.write(QByteArray(5000, 'x'));
    picture.close();
    AppSettings settings;
    MainWindow window;
    ViewManager views(&window, settings);
    window.show();
    ViewWindow* view = views.openView(place.path());
    QVERIFY(view);
    QSignalSpy finished(view->scanner(), &Scanner::finished);
    if (view->scanner()->isRunning())
        QVERIFY(finished.wait(10000));
    view->map()->setFileClassesStyle(true);
    NodeIndex photo = noNode;
    for (NodeIndex child : view->scanner()->tree()->children(view->scanner()->tree()->root()))
        photo = child;
    const QColor before = view->map()->baseColour(photo);
    // Cancel forgets the change
    answerDialog(false, [](SettingsDialog* dialog) {
        dialog->findChild<QCheckBox*>(QStringLiteral("changesDetection"))->setChecked(false);
    });
    window.configureAction->trigger();
    QVERIFY(settings.changesDetection);
    // OK: a new colour for the class of .jpg reaches the open map, and change detection goes off on the open scan
    answerDialog(true, [](SettingsDialog* dialog) {
        dialog->findChild<QCheckBox*>(QStringLiteral("changesDetection"))->setChecked(false);
        auto* list = dialog->findChild<QListWidget*>(QStringLiteral("fileClasses"));
        dialog->findChild<QToolButton*>(QStringLiteral("addClass"))->click();
        auto* extensions = dialog->findChild<QLineEdit*>(QStringLiteral("classExtensions"));
        extensions->setText(QStringLiteral("jpg"));
        emit extensions->textEdited(extensions->text());
        // The new class comes last; the earlier class of jpg is deleted, so the new one decides the colour
        for (int row = 0; row < list->count() - 1; ++row) {
            list->setCurrentRow(row);
            if (dialog->findChild<QLineEdit*>(QStringLiteral("classExtensions"))->text().split(QLatin1Char(';')).contains(QStringLiteral("jpg"))) {
                dialog->findChild<QToolButton*>(QStringLiteral("deleteClass"))->click();
                break;
            }
        }
    });
    window.configureAction->trigger();
    QVERIFY(!settings.changesDetection);
    QVERIFY(!view->scanner()->changesDetection());
    QCOMPARE(view->map()->baseColour(photo), QColor(0xcc, 0xcc, 0xcc));
    QVERIFY(view->map()->baseColour(photo) != before);
    // Kept for the next run
    QVERIFY(!AppSettings::load().changesDetection);
}

QTEST_MAIN(TestSettingsDialog)
#include "test_settings_dialog.moc"
