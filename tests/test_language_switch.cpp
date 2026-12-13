#include "core/age_text.h"
#include "core/scanner.h"
#include "core/us_english.h"
#include "ui/language_switch.h"
#include "ui/settings/appearance.h"
#include "ui/settings/settings_window.h"
#include "ui/app_settings.h"
#include "ui/log_console.h"
#include "ui/main_window.h"
#include "ui/start_dialog.h"
#include "ui/view_manager.h"
#include "ui/view_window.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QMenuBar>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTranslator>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QRadioButton>
#include <QSettings>

// --- Version ------------------------------------------------------------
// test_language_switch.cpp 2.0.47

// --- Version history ----------------------------------------------------
// v2.0.47: Every language's file and Qt's own file load; German shows and US English comes back
// v1.0.43: The tip's key stands outside its translated words, in its own translated name
// v1.0.29: Initial release: every window shows a new language at once, and US English again after it

namespace {

// A language for the test: every text in brackets, so a text that did not follow the switch stands out
class BracketLanguage : public QTranslator
{
public:
    bool isEmpty() const override { return false; }
    QString translate(const char* context, const char* sourceText, const char* disambiguation, int n) const override
    {
        Q_UNUSED(context)
        Q_UNUSED(disambiguation)
        QString text = QString::fromUtf8(sourceText);
        if (n >= 0)
            text.replace(QStringLiteral("(s)"), n == 1 ? QString() : QStringLiteral("s"));
        return QLatin1Char('[') + text + QLatin1Char(']');
    }
};

}  // namespace

class TestLanguageSwitch : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void every_window_shows_the_new_language_at_once_and_us_english_after_it();
    void texts_made_when_asked_follow_the_language_in_use();
    void every_language_has_its_file_and_qt_s_own();
    void german_shows_at_once_and_us_english_comes_back();
    void every_word_fits_in_every_language();
};

void TestLanguageSwitch::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    installUsEnglish();
}

void TestLanguageSwitch::every_window_shows_the_new_language_at_once_and_us_english_after_it()
{
    QTemporaryDir place;
    QFile file(place.filePath(QStringLiteral("notes.txt")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(QByteArray(1000, 'x'));
    file.close();
    AppSettings settings;
    MainWindow window;
    ViewManager views(&window, settings);
    window.resize(800, 600);
    window.show();
    ViewWindow* view = views.openView(place.path());
    QVERIFY(view);
    QSignalSpy finished(view->scanner(), &Scanner::finished);
    if (view->scanner()->isRunning())
        QVERIFY(finished.wait(20000));
    window.showStartDialog();
    auto* start = window.findChild<StartDialog*>();
    QVERIFY(start);
    QMenu* fileMenu = window.menuBar()->actions().first()->menu();
    auto* filterButton = view->findChild<QPushButton*>();
    QCOMPARE(fileMenu->title(), QStringLiteral("File"));

    BracketLanguage brackets;
    QVERIFY(QCoreApplication::installTranslator(&brackets));
    QCoreApplication::processEvents();
    QCOMPARE(fileMenu->title(), QStringLiteral("[File]"));
    QCOMPARE(window.newViewAction->text(), QStringLiteral("[New]"));
    QCOMPARE(window.backAction->toolTip(), QStringLiteral("[Go back] ([Backspace])"));
    QCOMPARE(window.masterStatusText(), QStringLiteral("[Master status: %1]").arg(QStringLiteral("[Ready]")));
    QCOMPARE(window.logConsole()->windowTitle(), QStringLiteral("[Chrono Disk Map Log Console]"));
    QCOMPARE(start->windowTitle(), QStringLiteral("[Choose your Space]"));
    QCOMPARE(start->findChild<QTabWidget*>()->tabText(1), QStringLiteral("[Snapshots]"));
    QCOMPARE(filterButton->text(), QStringLiteral("[Filter]"));
    QVERIFY(view->windowTitle().endsWith(QStringLiteral(" - [Ready]")));

    QVERIFY(QCoreApplication::removeTranslator(&brackets));
    QCoreApplication::processEvents();
    QCOMPARE(fileMenu->title(), QStringLiteral("File"));
    QCOMPARE(window.masterStatusText(), QStringLiteral("Master status: Ready"));
    QCOMPARE(start->windowTitle(), QStringLiteral("Choose your Space"));
    QCOMPARE(filterButton->text(), QStringLiteral("Filter"));
    QVERIFY(view->windowTitle().endsWith(QStringLiteral(" - Ready")));
}

void TestLanguageSwitch::texts_made_when_asked_follow_the_language_in_use()
{
    QCOMPARE(ageText(3600), QStringLiteral("1 hour ago"));
    BracketLanguage brackets;
    QVERIFY(QCoreApplication::installTranslator(&brackets));
    QCOMPARE(ageText(2 * 3600), QStringLiteral("[2 hours ago]"));
    QVERIFY(QCoreApplication::removeTranslator(&brackets));
    QCOMPARE(ageText(2 * 3600), QStringLiteral("2 hours ago"));
}

void TestLanguageSwitch::every_language_has_its_file_and_qt_s_own()
{
    for (const chrono_disk_map::Appearance::Language& language : chrono_disk_map::Appearance::languages()) {
        QTranslator program;
        QVERIFY2(program.load(QStringLiteral(":/i18n/chrono-disk-map_%1").arg(language.code)), qPrintable(language.code));
        // English has Qt's own words in the code; every other language has Qt's file beside the program's
        if (!language.code.startsWith(QLatin1String("en"))) {
            QTranslator qtTexts;
            QVERIFY2(qtTexts.load(QStringLiteral(":/i18n/qtbase_%1").arg(language.code)), qPrintable(language.code));
        }
    }
}

void TestLanguageSwitch::german_shows_at_once_and_us_english_comes_back()
{
    MainWindow window;
    QMenu* fileMenu = window.menuBar()->actions().first()->menu();
    chrono_disk_map::showLanguage(QStringLiteral("de"));
    QCoreApplication::processEvents();
    QCOMPARE(fileMenu->title(), QStringLiteral("Datei"));
    QCOMPARE(ageText(2 * 3600), QStringLiteral("vor 2 Stunden"));
    chrono_disk_map::showLanguage(QStringLiteral("en_US"));
    QCoreApplication::processEvents();
    QCOMPARE(fileMenu->title(), QStringLiteral("File"));
    QCOMPARE(ageText(2 * 3600), QStringLiteral("2 hours ago"));
}

namespace {

// The words of every button, dropdown, label and choice that is shown fit in the room it has (8.4 item 3)
QStringList cutWords(const QWidget& window, const QString& code)
{
    QStringList cut;
    for (QWidget* each : window.findChildren<QWidget*>()) {
        if (!each->isVisible())
            continue;
        const auto* label = qobject_cast<QLabel*>(each);
        if (label != nullptr && (label->wordWrap() || label->text().isEmpty()))
            continue;
        const bool hasWords = label != nullptr || qobject_cast<QAbstractButton*>(each) != nullptr
                              || qobject_cast<QComboBox*>(each) != nullptr;
        if (hasWords && each->width() < each->minimumSizeHint().width())
            cut << QStringLiteral("%1: %2 (%3 < %4)").arg(code, each->objectName().isEmpty()
                                                              ? QString::fromLatin1(each->metaObject()->className())
                                                              : each->objectName())
                        .arg(each->width()).arg(each->minimumSizeHint().width());
    }
    return cut;
}

}  // namespace

void TestLanguageSwitch::every_word_fits_in_every_language()
{
    QTemporaryDir place;
    QSettings store(place.filePath(QStringLiteral("settings.conf")), QSettings::IniFormat);
    chrono_disk_map::Appearance appearance(store);
    MainWindow main;
    main.resize(800, 600);
    main.show();
    main.showStartDialog();
    auto* start = main.findChild<StartDialog*>();
    QVERIFY(start);
    chrono_disk_map::SettingsWindow settings(store, appearance, AppSettings());
    settings.show();
    auto* sections = settings.findChild<QListWidget*>();
    QStringList cut;
    for (const chrono_disk_map::Appearance::Language& language : chrono_disk_map::Appearance::languages()) {
        appearance.setLanguage(language.code);
        QCoreApplication::processEvents();
        for (int row = 0; row < sections->count(); ++row) {
            sections->setCurrentRow(row);
            QCoreApplication::processEvents();
            cut << cutWords(settings, language.code + QLatin1Char('/') + sections->item(row)->text());
        }
        cut << cutWords(*start, language.code + QStringLiteral("/start"));
        cut << cutWords(main, language.code + QStringLiteral("/main"));
    }
    appearance.setLanguage(QStringLiteral("en_US"));
    QVERIFY2(cut.isEmpty(), qPrintable(cut.join(QLatin1Char('\n'))));
}

QTEST_MAIN(TestLanguageSwitch)
#include "test_language_switch.moc"
