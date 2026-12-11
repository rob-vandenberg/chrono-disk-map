#include "core/export_template.h"
#include "core/file_tree.h"
#include "core/filter.h"
#include "core/filter_run.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_export.cpp 0.2.18

// --- Version history ----------------------------------------------------
// v0.2.18: Initial release

// The export's template language and configurations (SPECIFICATION.md 13.1), on a tree of the test's own
class TestExport : public QObject
{
    Q_OBJECT

private slots:
    void the_tags_write_the_element();
    void the_commands_format_and_decide();
    void grouped_by_folder_writes_the_example_of_the_specification();
    void the_built_in_configurations_write_what_they_promise();
    void a_filter_leaves_out_what_does_not_match();
    void a_preview_stops_at_its_length();

private:
    static EntryData entry(const char* name, qint64 diskSize, bool folder = false);
    static FileTree makeTree();
    static QString exportOf(const FileTree& tree, const ExportConfiguration& configuration,
                            const FilterRun* filter = nullptr);
    static ExportConfiguration withDetail(const QString& detail);
};

EntryData TestExport::entry(const char* name, qint64 diskSize, bool folder)
{
    EntryData data;
    data.name = name;
    data.size = diskSize;
    data.diskSize = diskSize;
    data.flags = folder ? NodeFlag::folder | NodeFlag::scanned : 0;
    data.modifyTime = 1700000000;  // 2023-11-14 22:13:20 UTC
    return data;
}

// /home/user: video.mp4 (5.8MB), notes.pdf (1.0MB), docs/ with a.txt (2KB) and b.txt (1KB)
FileTree TestExport::makeTree()
{
    FileTree tree(entry("/home/user", 0, true));
    tree.appendChildren(tree.root(), {entry("video.mp4", 6081740), entry("notes.pdf", 1048576), entry("docs", 0, true)});
    NodeIndex docs = noNode;
    for (NodeIndex child : tree.children(tree.root()))
        if (tree.name(child) == QStringLiteral("docs"))
            docs = child;
    tree.appendChildren(docs, {entry("a.txt", 2048), entry("b.txt", 1024)});
    return tree;
}

QString TestExport::exportOf(const FileTree& tree, const ExportConfiguration& configuration, const FilterRun* filter)
{
    ExportGenerator generator(tree, tree.root(), filter, configuration, 1700000000);
    QString out;
    while (!generator.write(out, 1000)) {
    }
    return out;
}

ExportConfiguration TestExport::withDetail(const QString& detail)
{
    ExportConfiguration configuration;
    configuration.detail = detail;
    return configuration;
}

void TestExport::the_tags_write_the_element()
{
    const FileTree tree = makeTree();
    ExportConfiguration configuration = withDetail(QStringLiteral(
        "{ if {<%nestinglevel%>} == {1} ? {<%file%>|<%filename%>|<%fileext%>|<%path%>|<%sizebytes%>|<%isfile%>|"
        "<%containsfiles%>|<%count%>{&br}}}"));
    configuration.fineSorting = ExportConfiguration::byName;
    QCOMPARE(exportOf(tree, configuration),
             QStringLiteral("docs|docs||/home/user|3072|false|true|2\n"
                            "notes.pdf|notes|pdf|/home/user|1048576|true|false|0\n"
                            "video.mp4|video|mp4|/home/user|6081740|true|false|0\n"));
    // Header and footer count the whole export
    configuration = ExportConfiguration();
    configuration.header = QStringLiteral("<%pathfile%>: <%count%> <%filecount%> <%foldercount%> <%localcount%>");
    QCOMPARE(exportOf(tree, configuration), QStringLiteral("/home/user: 5 4 1 3"));
    configuration.header = QStringLiteral("<%filemodifydate%> <%unknown%>");
    QCOMPARE(exportOf(tree, configuration).section(QLatin1Char(' '), 1), QStringLiteral("<%unknown%>"));
}

void TestExport::the_commands_format_and_decide()
{
    const FileTree tree = makeTree();
    auto header = [&tree](const char* text) {
        ExportConfiguration configuration;
        configuration.header = QLatin1String(text);
        return exportOf(tree, configuration);
    };
    QCOMPARE(header("{leftpad{ab}{.}{5}}|{rightpad{ab}{-}{4}}|{leftpad{abcdef}{ }{3}}"), QStringLiteral("...ab|ab--|abcdef"));
    QCOMPARE(header("{&curlyop}{&curlycl}{&angleop}{&anglecl}a{&tab}b"), QStringLiteral("{}<>a\tb"));
    QCOMPARE(header("{if{10}>9?{num}:{text}} {if{abc}<abd?{yes}:{no}} {if{1}!={1}?{x}:{y}}"), QStringLiteral("num yes y"));
    QCOMPARE(header("{script} a b\n{&br}c"), QStringLiteral("ab\nc"));
    QCOMPARE(header("plain {not a command"), QStringLiteral("plain {not a command"));
    ExportConfiguration nested = withDetail(QStringLiteral("{nest{-}}<%file%>{&br}"));
    nested.blockSorting = ExportConfiguration::foldersFirst;
    nested.fineSorting = ExportConfiguration::byName;
    QCOMPARE(exportOf(tree, nested), QStringLiteral("user\n-docs\n--a.txt\n--b.txt\n-notes.pdf\n-video.mp4\n"));
}

void TestExport::grouped_by_folder_writes_the_example_of_the_specification()
{
    const FileTree tree = makeTree();
    const ExportConfiguration grouped = builtInExportConfigurations()[2];
    QCOMPARE(grouped.name, QStringLiteral("Grouped by folder"));
    QCOMPARE(exportOf(tree, grouped), QStringLiteral("\n/home/user [6.8MB]\n"
                                                     "  [   5.8MB] video.mp4\n"
                                                     "  [   1.0MB] notes.pdf\n"
                                                     "\n/home/user/docs [3KB]\n"
                                                     "  [     2KB] a.txt\n"
                                                     "  [     1KB] b.txt\n"));
}

void TestExport::the_built_in_configurations_write_what_they_promise()
{
    const FileTree tree = makeTree();
    const std::vector<ExportConfiguration> all = builtInExportConfigurations();
    QCOMPARE(all.size(), std::size_t(5));
    QCOMPARE(exportOf(tree, all[1]), QStringLiteral("\n/home/user/docs [3KB]\n"));
    QCOMPARE(exportOf(tree, all[3]), QStringLiteral("/home/user/video.mp4\n/home/user/notes.pdf\n"
                                                    "/home/user/docs/a.txt\n/home/user/docs/b.txt\n"));
    QCOMPARE(exportOf(tree, all[4]), QStringLiteral("Total size: 6.8MB\nFolders   : 1\nFiles     : 4\n"));
    for (const ExportConfiguration& configuration : all)
        QVERIFY(configuration.builtIn);
    QCOMPARE(all[0].name, QStringLiteral("Chrono Disk Map snapshot"));
    QVERIFY(all[0].binary);
}

void TestExport::a_filter_leaves_out_what_does_not_match()
{
    const FileTree tree = makeTree();
    Filter filter;
    QVERIFY(filter.parse(QStringLiteral("*.txt"), {}));
    FilterRun run;
    run.start(tree, filter, 1700000000);
    while (run.hasWork())
        run.work(1000);
    QCOMPARE(exportOf(tree, builtInExportConfigurations()[3], &run),
             QStringLiteral("/home/user/docs/a.txt\n/home/user/docs/b.txt\n"));
    QCOMPARE(exportOf(tree, builtInExportConfigurations()[4], &run),
             QStringLiteral("Total size: 3KB\nFolders   : 1\nFiles     : 2\n"));
}

void TestExport::a_preview_stops_at_its_length()
{
    const FileTree tree = makeTree();
    ExportGenerator generator(tree, tree.root(), nullptr, builtInExportConfigurations()[3], 0);
    QString out;
    QVERIFY(generator.write(out, 1000, 10));
    QVERIFY(generator.isPartial());
    QCOMPARE(out, QStringLiteral("/home/user/video.mp4\n"));
}

QTEST_GUILESS_MAIN(TestExport)
#include "test_export.moc"
