#include "core/applications.h"
#include "core/desktop_entry.h"
#include "core/service_menus.h"

#include <QDir>
#include <QFile>
#include <QMimeDatabase>
#include <QTemporaryDir>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_desktop_files.cpp 0.1.16

// --- Version history ----------------------------------------------------
// v0.1.16: Initial release

// The desktop entries and the menu additions of installed programs (SPECIFICATION.md 6.5), on files of the test's
// own, in data and settings folders of its own
class TestDesktopFiles : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();
    void a_desktop_file_is_read_with_its_names_and_lists();
    void exec_lines_are_split_and_filled_in();
    void open_with_puts_the_default_first_and_leaves_out_what_was_removed();
    void menu_additions_fit_the_kind_and_one_element();

private:
    void write(const QString& relativePath, const QByteArray& text, bool executable = false);
    QTemporaryDir* m_home = nullptr;
    QTemporaryDir* m_system = nullptr;
    QTemporaryDir* m_config = nullptr;
};

void TestDesktopFiles::initTestCase()
{
    // Qt reads the system's kinds of files once, from the data folders as they are now, before the tests change them
    QVERIFY(QMimeDatabase().mimeTypeForName(QStringLiteral("image/png")).isValid());
}

void TestDesktopFiles::init()
{
    m_home = new QTemporaryDir;
    m_system = new QTemporaryDir;
    m_config = new QTemporaryDir;
    qputenv("XDG_DATA_HOME", QFile::encodeName(m_home->path()));
    qputenv("XDG_DATA_DIRS", QFile::encodeName(m_system->path()));
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(m_config->path()));
    qputenv("XDG_CONFIG_DIRS", QFile::encodeName(m_config->path() + QStringLiteral("/none")));
    qputenv("XDG_CURRENT_DESKTOP", "TEST");
}

void TestDesktopFiles::cleanup()
{
    delete m_home;
    delete m_system;
    delete m_config;
}

void TestDesktopFiles::write(const QString& path, const QByteArray& text, bool executable)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(text);
    file.close();
    if (executable)
        file.setPermissions(file.permissions() | QFile::ExeOwner);
}

void TestDesktopFiles::a_desktop_file_is_read_with_its_names_and_lists()
{
    const QString path = m_home->filePath(QStringLiteral("a.desktop"));
    write(path, "# a comment\n[Desktop Entry]\nName=Viewer\nName[xx]=Other\nComment=Line\\sone\\ntwo\n"
                "MimeType=image/png;image/jpeg;;text/a\\;b;\nName=Second\n[Desktop Action x]\nName=Act\n");
    DesktopFile file;
    QVERIFY(file.read(path));
    QCOMPARE(file.value(QStringLiteral("Desktop Entry"), QStringLiteral("Name")), QStringLiteral("Viewer"));
    QCOMPARE(file.value(QStringLiteral("Desktop Entry"), QStringLiteral("Comment")), QStringLiteral("Line one\ntwo"));
    QCOMPARE(file.list(QStringLiteral("Desktop Entry"), QStringLiteral("MimeType")),
             (QStringList{QStringLiteral("image/png"), QStringLiteral("image/jpeg"), QStringLiteral("text/a;b")}));
    QVERIFY(file.hasGroup(QStringLiteral("Desktop Action x")));
    QVERIFY(!DesktopFile().read(m_home->filePath(QStringLiteral("missing.desktop"))));
}

void TestDesktopFiles::exec_lines_are_split_and_filled_in()
{
    QCOMPARE(splitExecLine(QStringLiteral("prog  --a \"two words\" \"q\\\"uote\"")),
             (QStringList{QStringLiteral("prog"), QStringLiteral("--a"), QStringLiteral("two words"),
                          QStringLiteral("q\"uote")}));
    QVERIFY(splitExecLine(QStringLiteral("prog \"open")).isEmpty());  // a quote never closed
    const QString file = QStringLiteral("/tmp/a b.jpg");
    QCOMPARE(expandExecLine(QStringLiteral("viewer %F --x"), file, QStringLiteral("V"), QString(), QString()),
             (QStringList{QStringLiteral("viewer"), file, QStringLiteral("--x")}));
    QCOMPARE(expandExecLine(QStringLiteral("viewer %u"), file, QString(), QString(), QString()),
             (QStringList{QStringLiteral("viewer"), QStringLiteral("file:///tmp/a%20b.jpg")}));
    QCOMPARE(expandExecLine(QStringLiteral("v %i --name=%c %d 100%%"), file, QStringLiteral("V"),
                            QStringLiteral("pic"), QString()),
             (QStringList{QStringLiteral("v"), QStringLiteral("--icon"), QStringLiteral("pic"),
                          QStringLiteral("--name=V"), QStringLiteral("100%")}));
    QVERIFY(programExists(QStringLiteral("sh")));
    QVERIFY(!programExists(QStringLiteral("no-such-program-anywhere")));
}

void TestDesktopFiles::open_with_puts_the_default_first_and_leaves_out_what_was_removed()
{
    auto entry = [](const char* name, const char* mime) {
        return QByteArray("[Desktop Entry]\nType=Application\nName=") + name + "\nExec=sh %f\nMimeType=" + mime + ";\n";
    };
    write(m_system->filePath(QStringLiteral("applications/alpha.desktop")), entry("Alpha", "image/png"));
    write(m_system->filePath(QStringLiteral("applications/beta.desktop")), entry("Beta", "image/png"));
    write(m_system->filePath(QStringLiteral("applications/gamma.desktop")), entry("Gamma", "image/png"));
    write(m_system->filePath(QStringLiteral("applications/text.desktop")), entry("Texter", "text/plain"));
    write(m_system->filePath(QStringLiteral("applications/gone.desktop")),
          "[Desktop Entry]\nType=Application\nName=Gone\nExec=no-such-program-anywhere %f\nMimeType=image/png;\n");
    // The person's own copy of Alpha hides the system's
    write(m_home->filePath(QStringLiteral("applications/alpha.desktop")), entry("Alpha Mine", "image/png"));
    write(m_config->filePath(QStringLiteral("mimeapps.list")),
          "[Default Applications]\nimage/png=gamma.desktop\n[Removed Associations]\nimage/png=beta.desktop;\n");
    const std::vector<Application> installed = installedApplications();
    const std::vector<Application> forPng = applicationsFor(QMimeDatabase().mimeTypeForName(QStringLiteral("image/png")), installed);
    QStringList names;
    for (const Application& application : forPng)
        names << application.name;
    QCOMPARE(names, (QStringList{QStringLiteral("Gamma"), QStringLiteral("Alpha Mine")}));
    // The default comes first, also when it is set in a less important file than an added program
    write(m_config->filePath(QStringLiteral("mimeapps.list")),
          "[Added Associations]\nimage/png=alpha.desktop;\n");
    write(m_system->filePath(QStringLiteral("applications/mimeapps.list")),
          "[Default Applications]\nimage/png=gamma.desktop\n");
    names.clear();
    for (const Application& application : applicationsFor(QMimeDatabase().mimeTypeForName(QStringLiteral("image/png")), installed))
        names << application.name;
    QCOMPARE(names.first(), QStringLiteral("Gamma"));
    write(m_config->filePath(QStringLiteral("mimeapps.list")),
          "[Default Applications]\nimage/png=gamma.desktop\n[Removed Associations]\nimage/png=beta.desktop;\n");
    // A removal in the system's file does not take away what the person's own file added
    write(m_system->filePath(QStringLiteral("applications/mimeapps.list")),
          "[Removed Associations]\nimage/png=gamma.desktop;alpha.desktop;\n");
    names.clear();
    for (const Application& application : applicationsFor(QMimeDatabase().mimeTypeForName(QStringLiteral("image/png")), installed))
        names << application.name;
    QCOMPARE(names, QStringList{QStringLiteral("Gamma")});
    // A C source is also text
    names.clear();
    for (const Application& application : applicationsFor(QMimeDatabase().mimeTypeForName(QStringLiteral("text/x-csrc")), installed))
        names << application.name;
    QCOMPARE(names, QStringList{QStringLiteral("Texter")});
}

void TestDesktopFiles::menu_additions_fit_the_kind_and_one_element()
{
    const QString system = m_system->filePath(QStringLiteral("kio/servicemenus/"));
    write(system + QStringLiteral("images.desktop"),
          "[Desktop Entry]\nType=Service\nMimeType=image/*;\nActions=show;\nX-KDE-Submenu=Pictures\n"
          "[Desktop Action show]\nName=Show it\nExec=sh %f\n");
    write(system + QStringLiteral("two.desktop"),
          "[Desktop Entry]\nType=Service\nMimeType=all/all;\nX-KDE-RequiredNumberOfUrls=2\nActions=a;\n"
          "[Desktop Action a]\nName=Compare two\nExec=sh %U\n");
    write(system + QStringLiteral("missing.desktop"),
          "[Desktop Entry]\nType=Service\nMimeType=all/all;\nActions=a;\n"
          "[Desktop Action a]\nName=Not installed\nExec=no-such-program-anywhere %f\n");
    write(system + QStringLiteral("folders.desktop"),
          "[Desktop Entry]\nType=Service\nMimeType=inode/directory;\nX-KDE-Priority=TopLevel\nActions=a;\n"
          "[Desktop Action a]\nName=Folder action\nExec=sh %f\n");
    write(m_system->filePath(QStringLiteral("kservices5/ServiceMenus/old.desktop")),
          "[Desktop Entry]\nType=Service\nServiceTypes=KonqPopupMenu/Plugin,image/png\nActions=a\n"
          "[Desktop Action a]\nName=Old style\nExec=sh %u\n");
    // The person's own: only an executable file counts
    write(m_home->filePath(QStringLiteral("kio/servicemenus/mine.desktop")),
          "[Desktop Entry]\nType=Service\nMimeType=all/allfiles;\nActions=a;\n"
          "[Desktop Action a]\nName=Mine\nExec=sh %f\n", true);
    write(m_home->filePath(QStringLiteral("kio/servicemenus/stranger.desktop")),
          "[Desktop Entry]\nType=Service\nMimeType=all/all;\nActions=a;\n"
          "[Desktop Action a]\nName=Not executable\nExec=sh %f\n");
    const QMimeDatabase database;
    QStringList names;
    for (const ServiceAction& action : serviceActionsFor(database.mimeTypeForName(QStringLiteral("image/png")), false))
        names << (action.submenu.isEmpty() ? QString() : action.submenu + QStringLiteral(" > ")) + action.name;
    names.sort();
    QCOMPARE(names, (QStringList{QStringLiteral("Mine"), QStringLiteral("Old style"), QStringLiteral("Pictures > Show it")}));
    names.clear();
    for (const ServiceAction& action : serviceActionsFor(database.mimeTypeForName(QStringLiteral("inode/directory")), true)) {
        names << action.name;
        QVERIFY(action.topLevel);
    }
    QCOMPARE(names, QStringList{QStringLiteral("Folder action")});
}

QTEST_GUILESS_MAIN(TestDesktopFiles)
#include "test_desktop_files.moc"
