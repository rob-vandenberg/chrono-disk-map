#include "core/export_configurations.h"
#include "core/file_tree.h"
#include "ui/export_window.h"

#include <QApplication>
#include <QFile>
#include "ui/c_message_box.h"
#include <QSettings>
#include <QStandardPaths>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QToolButton>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

// --- Version ------------------------------------------------------------
// test_export_window.cpp 1.0.40

// --- Version history ----------------------------------------------------
// v1.0.40: CMessageBox in place of QMessageBox (application-requirements.md 2.1)
// v0.2.18: Initial release

// The export window (SPECIFICATION.md 13.1): preview, export to a file, storing, deleting, importing and exporting
// configurations
class TestExportWindow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void the_preview_follows_the_configuration_and_its_edits();
    void the_whole_export_goes_to_a_file_or_says_why_not();
    void a_stored_configuration_is_kept_and_can_be_deleted();
    void a_configuration_travels_as_a_file();

private:
    static FileTree makeTree();
    static void answerNextQuestion(CMessageBox::StandardButton button);
};

void TestExportWindow::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);  // the settings go to a test folder, never the user's
}

void TestExportWindow::init()
{
    QSettings().remove(QStringLiteral("exportConfigurations"));
}

FileTree TestExportWindow::makeTree()
{
    auto entry = [](const char* name, qint64 size, bool folder) {
        EntryData data;
        data.name = name;
        data.size = data.diskSize = size;
        data.flags = folder ? NodeFlag::folder | NodeFlag::scanned : 0;
        return data;
    };
    FileTree tree(entry("/data", 0, true));
    tree.appendChildren(tree.root(), {entry("big.iso", 5000000, false), entry("small.txt", 100, false)});
    return tree;
}

void TestExportWindow::answerNextQuestion(CMessageBox::StandardButton button)
{
    QTimer::singleShot(0, [button] {
        auto* box = qobject_cast<CMessageBox*>(QApplication::activeModalWidget());
        QVERIFY(box);
        box->button(button)->click();
    });
}

void TestExportWindow::the_preview_follows_the_configuration_and_its_edits()
{
    const FileTree tree = makeTree();
    ExportWindow window(tree, tree.root(), nullptr);
    QCOMPARE(window.windowTitle(), QStringLiteral("Chrono Disk Map - Export current view focus"));
    window.chooseConfiguration(QStringLiteral("Simple file list"));
    QTRY_COMPARE_WITH_TIMEOUT(window.previewText(), QStringLiteral("/data/big.iso\n/data/small.txt\n"), 5000);
    QVERIFY(!window.tabs()->isVisibleTo(&window));  // the tabs only while editing
    window.findChild<QToolButton*>()->click();
    QVERIFY(window.tabs()->isVisibleTo(&window));
    // An edit of the detail shows at once
    auto* detail = qobject_cast<QPlainTextEdit*>(window.tabs()->widget(2));
    QVERIFY(detail);
    detail->setPlainText(QStringLiteral("<%file%>;"));
    QTRY_COMPARE_WITH_TIMEOUT(window.previewText(), QStringLiteral("data;big.iso;small.txt;"), 5000);
    QVERIFY(!window.deleteAction->isEnabled());  // what the program comes with cannot be deleted
}

void TestExportWindow::the_whole_export_goes_to_a_file_or_says_why_not()
{
    const FileTree tree = makeTree();
    ExportWindow window(tree, tree.root(), nullptr);
    window.chooseConfiguration(QStringLiteral("Summary"));
    QTemporaryDir place;
    const QString path = place.filePath(QStringLiteral("sum.txt"));
    QVERIFY(window.exportToFile(path));
    QFile written(path);
    QVERIFY(written.open(QIODevice::ReadOnly));
    QCOMPARE(QString::fromUtf8(written.readAll()), QStringLiteral("Total size: 4.8MB\nFolders   : 0\nFiles     : 2\n"));
    // A place that cannot be written: a message, and nothing is left behind
    answerNextQuestion(CMessageBox::Ok);
    QVERIFY(!window.exportToFile(place.filePath(QStringLiteral("missing/sum.txt"))));
}

void TestExportWindow::a_stored_configuration_is_kept_and_can_be_deleted()
{
    const FileTree tree = makeTree();
    {
        ExportWindow window(tree, tree.root(), nullptr);
        window.chooseConfiguration(QStringLiteral("Simple file list"));
        window.storeConfiguration(QStringLiteral("Mine"));
        QCOMPARE(window.currentConfiguration().name, QStringLiteral("Mine"));
        QVERIFY(window.deleteAction->isEnabled());
    }
    const std::vector<ExportConfiguration> stored = loadExportConfigurations();
    QCOMPARE(stored.back().name, QStringLiteral("Mine"));
    QVERIFY(!stored.back().builtIn);
    ExportWindow window(tree, tree.root(), nullptr);
    window.chooseConfiguration(QStringLiteral("Mine"));
    answerNextQuestion(CMessageBox::Cancel);  // asked first: Cancel keeps it
    window.deleteAction->trigger();
    QCOMPARE(loadExportConfigurations().back().name, QStringLiteral("Mine"));
    answerNextQuestion(CMessageBox::Yes);
    window.deleteAction->trigger();
    QCOMPARE(loadExportConfigurations().size(), builtInExportConfigurations().size());
}

void TestExportWindow::a_configuration_travels_as_a_file()
{
    const FileTree tree = makeTree();
    ExportWindow window(tree, tree.root(), nullptr);
    window.chooseConfiguration(QStringLiteral("Grouped by folder"));
    QTemporaryDir place;
    const QString path = place.filePath(QStringLiteral("grouped.cdmexport"));
    QVERIFY(window.exportConfiguration(path));
    // Imported, it comes in under a free name, the same in every other way
    QVERIFY(window.importConfiguration(path));
    ExportConfiguration imported = window.currentConfiguration();
    QCOMPARE(imported.name, QStringLiteral("Grouped by folder (2)"));
    ExportConfiguration original = builtInExportConfigurations()[2];
    QCOMPARE(imported.detail, original.detail);
    QCOMPARE(imported.blockSorting, original.blockSorting);
    QVERIFY(imported.descending);
    // A file that is no configuration is refused with a message
    QFile other(place.filePath(QStringLiteral("other.cdmexport")));
    QVERIFY(other.open(QIODevice::WriteOnly));
    other.write("<html/>");
    other.close();
    answerNextQuestion(CMessageBox::Ok);
    QVERIFY(!window.importConfiguration(other.fileName()));
}

QTEST_MAIN(TestExportWindow)
#include "test_export_window.moc"
