#include "app/qt_arguments.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_qt_arguments.cpp 0.0.1

// --- Version history ----------------------------------------------------
// v0.0.1: Initial release: Qt is given -nograb (L-9)

class TestQtArguments : public QObject
{
    Q_OBJECT

private slots:
    void qt_is_given_nograb_right_after_the_program_name();
    void the_program_arguments_follow_in_their_order();
};

void TestQtArguments::qt_is_given_nograb_right_after_the_program_name()
{
    char program[] = "chrono-disk-map";
    char* original[] = {program, nullptr};
    QtArguments qt(1, original);
    QCOMPARE(qt.count(), 2);
    QCOMPARE(QByteArray(qt.values()[0]), QByteArray("chrono-disk-map"));
    QCOMPARE(QByteArray(qt.values()[1]), QByteArray("-nograb"));
    QCOMPARE(qt.values()[2], nullptr);
}

void TestQtArguments::the_program_arguments_follow_in_their_order()
{
    char program[] = "chrono-disk-map";
    char first[] = "/data";
    char second[] = "--example";
    char* original[] = {program, first, second, nullptr};
    QtArguments qt(3, original);
    QCOMPARE(qt.count(), 4);
    QCOMPARE(QByteArray(qt.values()[1]), QByteArray("-nograb"));
    QCOMPARE(QByteArray(qt.values()[2]), QByteArray("/data"));
    QCOMPARE(QByteArray(qt.values()[3]), QByteArray("--example"));
}

QTEST_GUILESS_MAIN(TestQtArguments)
#include "test_qt_arguments.moc"
