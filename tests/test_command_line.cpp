#include "core/command_line.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_command_line.cpp 0.2.21

// --- Version history ----------------------------------------------------
// v0.2.21: Initial release

// Reading the command line (SPECIFICATION.md 15.4)
class TestCommandLine : public QObject
{
    Q_OBJECT

private slots:
    void the_example_of_the_specification_is_read();
    void several_paths_and_commands_in_any_order();
    void what_cannot_be_read_names_the_command();
};

void TestCommandLine::the_example_of_the_specification_is_read()
{
    std::vector<Command> commands;
    QVERIFY(parseCommandLine({QStringLiteral("scan"), QStringLiteral("/home"), QStringLiteral("filter"), QStringLiteral(">1gb"),
                              QStringLiteral("export"), QStringLiteral("Simple file list"), QStringLiteral("big-files.txt"),
                              QStringLiteral("autoclose")},
                             commands, nullptr));
    QCOMPARE(commands.size(), std::size_t(4));
    QCOMPARE(commands[0].kind, Command::Kind::scan);
    QCOMPARE(commands[0].values, QStringList{QStringLiteral("/home")});
    QCOMPARE(commands[1].values, QStringList{QStringLiteral(">1gb")});
    QCOMPARE(commands[2].kind, Command::Kind::exportTo);
    QCOMPARE(commands[2].values, (QStringList{QStringLiteral("Simple file list"), QStringLiteral("big-files.txt")}));
    QCOMPARE(commands[3].kind, Command::Kind::autoclose);
}

void TestCommandLine::several_paths_and_commands_in_any_order()
{
    std::vector<Command> commands;
    QVERIFY(parseCommandLine({QStringLiteral("autoclose"), QStringLiteral("SCAN"), QStringLiteral("/a;/b; ;"),
                              QStringLiteral("load"), QStringLiteral("old.cdmsnap")},
                             commands, nullptr));
    QCOMPARE(commands.size(), std::size_t(3));
    QCOMPARE(commands[1].values, (QStringList{QStringLiteral("/a"), QStringLiteral("/b")}));
    QCOMPARE(commands[2].kind, Command::Kind::load);
    QVERIFY(parseCommandLine({}, commands, nullptr));
    QVERIFY(commands.empty());
}

void TestCommandLine::what_cannot_be_read_names_the_command()
{
    std::vector<Command> commands;
    QString error;
    QVERIFY(!parseCommandLine({QStringLiteral("scna"), QStringLiteral("/home")}, commands, &error));
    QVERIFY(error.contains(QStringLiteral("\"scna\"")));
    QVERIFY(!parseCommandLine({QStringLiteral("scan")}, commands, &error));
    QVERIFY(error.contains(QStringLiteral("scan")));
    QVERIFY(!parseCommandLine({QStringLiteral("scan"), QStringLiteral("/home"), QStringLiteral("export"), QStringLiteral("x")},
                              commands, &error));
    QVERIFY(error.contains(QStringLiteral("export")));
    QVERIFY(!parseCommandLine({QStringLiteral("filter"), QStringLiteral(">1gb")}, commands, &error));
    QVERIFY(error.contains(QStringLiteral("before it")));
}

QTEST_GUILESS_MAIN(TestCommandLine)
#include "test_command_line.moc"
