#include "core/age_text.h"
#include "core/scanner.h"
#include "core/us_english.h"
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

// --- Version ------------------------------------------------------------
// test_language_switch.cpp 1.0.43

// --- Version history ----------------------------------------------------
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

QTEST_MAIN(TestLanguageSwitch)
#include "test_language_switch.moc"
