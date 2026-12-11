#include "core/file_tree.h"
#include "core/filter.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_filter.cpp 0.1.13

// --- Version history ----------------------------------------------------
// v0.1.13: Initial release

// The filter's grammar (SPECIFICATION.md 8.6), on single files with a known context
class TestFilter : public QObject
{
    Q_OBJECT

private slots:
    void every_example_of_the_specification_is_read();
    void a_condition_that_cannot_be_read_is_refused();
    void names_sizes_and_ages_are_matched();
    void tags_count_with_the_folders_above();
    void attributes_classes_and_folders_are_matched();

private:
    static constexpr qint64 now = 1'800'000'000;
    static EntryData file(const char* name, qint64 diskSize, qint64 ageSeconds, quint16 flags = 0);
    static bool shows(const QString& text, const FileTree& tree, NodeIndex file, FilterContext context = {});
};

EntryData TestFilter::file(const char* name, qint64 diskSize, qint64 ageSeconds, quint16 flags)
{
    EntryData data;
    data.name = name;
    data.diskSize = diskSize;
    data.size = diskSize;
    data.flags = flags;
    data.modifyTime = static_cast<quint32>(now - ageSeconds);
    data.createTime = data.modifyTime;
    data.accessTime = static_cast<quint32>(now - 10);
    return data;
}

bool TestFilter::shows(const QString& text, const FileTree& tree, NodeIndex file, FilterContext context)
{
    Filter filter;
    const std::vector<FilterClass> classes{{QStringLiteral("Audio/Music"), {QStringLiteral("mp3")}, false}};
    if (!filter.parse(text, classes))
        qFatal("the filter \"%s\" was not read", qPrintable(text));
    context.folderMatches = 0;
    for (NodeIndex up = tree.node(file).parent; up != noNode && up != tree.root(); up = tree.node(up).parent)
        context.folderMatches |= filter.folderBits(tree.name(up));
    return filter.matches(tree, file, context, now);
}

void TestFilter::every_example_of_the_specification_is_read()
{
    const std::vector<FilterClass> classes{{QStringLiteral("Audio/Music"), {QStringLiteral("mp3")}, false}};
    for (const char* text : {"*.jpg;>100kb;>2weeks", ":red;:yellow", ":tag:red+yellow", "|*.exe;|*.dll",
                             "|*.exe;|*.dll;\\*temp*;|\\*windows*", ":attr:h-x", "|:attr:h", ":attr:h,-x",
                             "s>1mb", "d<16k", "m<10s", ">1gb", "<16k", ":tag:r+y", ":all", ":class:Audio/Music",
                             "c>3 days", "a<1 hour", "report?.txt", ">2 months", "<1year", ""}) {
        Filter filter;
        QString error;
        QVERIFY2(filter.parse(QString::fromLatin1(text), classes, &error), qPrintable(text + (": " + error)));
    }
}

void TestFilter::a_condition_that_cannot_be_read_is_refused()
{
    for (const char* text : {">12 parsecs", ":purple", ":attr:q", ":class:Nothing", "q>5mb", "\\"}) {
        Filter filter;
        QString error;
        QVERIFY2(!filter.parse(QString::fromLatin1(text), {}, &error), text);
        QVERIFY(!error.isEmpty());
    }
}

void TestFilter::names_sizes_and_ages_are_matched()
{
    FileTree tree(file("/", 0, 0, NodeFlag::folder));
    const NodeIndex first = tree.appendChildren(tree.root(), {file("Photo.JPG", 200 * 1024, 30 * 86400),
                                                              file("small.jpg", 50 * 1024, 30 * 86400),
                                                              file("new.jpg", 200 * 1024, 3600),
                                                              file("tool.exe", 10, 0)});
    QVERIFY(shows("*.jpg;>100kb;>2weeks", tree, first));          // case-insensitive name, big and old
    QVERIFY(!shows("*.jpg;>100kb;>2weeks", tree, first + 1));     // too small
    QVERIFY(!shows("*.jpg;>100kb;>2weeks", tree, first + 2));     // too new
    QVERIFY(shows("|*.exe;|*.dll", tree, first));
    QVERIFY(!shows("|*.exe;|*.dll", tree, first + 3));
    QVERIFY(shows("m<2h", tree, first + 2));
    QVERIFY(shows("a<1min", tree, first));
    QVERIFY(!shows("s>1mb", tree, first));
}

void TestFilter::tags_count_with_the_folders_above()
{
    FileTree tree(file("/", 0, 0, NodeFlag::folder));
    const NodeIndex only = tree.appendChildren(tree.root(), {file("a", 1, 0)});
    const int red = 1 << 1, yellow = 1 << 2;
    QVERIFY(shows(":red", tree, only, {red, 0}));
    QVERIFY(!shows(":red", tree, only, {yellow, 0}));
    QVERIFY(shows(":tag:red+yellow", tree, only, {yellow, 0}));   // any of them
    QVERIFY(!shows(":red;:yellow", tree, only, {yellow, 0}));     // every condition
    QVERIFY(shows(":red;:yellow", tree, only, {red | yellow, 0})); // a yellow file in a red folder
    QVERIFY(shows(":all", tree, only, {yellow, 0}));
    QVERIFY(!shows(":all", tree, only, {0, 0}));
    QVERIFY(!shows(":tag:y-r", tree, only, {red | yellow, 0}));
}

void TestFilter::attributes_classes_and_folders_are_matched()
{
    FileTree tree(file("/", 0, 0, NodeFlag::folder));
    const NodeIndex top = tree.appendChildren(tree.root(), {file("Temp", 0, 0, NodeFlag::folder),
                                                            file("windows", 0, 0, NodeFlag::folder)});
    const NodeIndex inTemp = tree.appendChildren(top, {file(".hidden", 1, 0, NodeFlag::hidden),
                                                       file(".script", 1, 0, NodeFlag::hidden | NodeFlag::executable),
                                                       file("song.MP3", 1, 0)});
    const NodeIndex inWindows = tree.appendChildren(top + 1, {file("tempfile", 1, 0)});
    QVERIFY(shows(":attr:h-x", tree, inTemp));
    QVERIFY(!shows(":attr:h-x", tree, inTemp + 1));
    QVERIFY(!shows("|:attr:h", tree, inTemp));
    QVERIFY(shows("|:attr:h", tree, inTemp + 2));
    QVERIFY(shows(":class:audio/music", tree, inTemp + 2));
    QVERIFY(!shows(":class:Audio/Music", tree, inTemp));
    QVERIFY(shows("\\*temp*", tree, inTemp + 2));                 // a folder at any depth, not the file's name
    QVERIFY(!shows("\\*temp*", tree, inWindows));
    QVERIFY(!shows("|*.exe;|*.dll;\\*temp*;|\\*windows*", tree, inWindows));
}

QTEST_GUILESS_MAIN(TestFilter)
#include "test_filter.moc"
