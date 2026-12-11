#include "core/size_text.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_size_text.cpp 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release: sizes as SPECIFICATION.md 5.2.6 writes them

class TestSizeText : public QObject
{
    Q_OBJECT

private slots:
    void sizes_are_written_as_the_map_shows_them_data();
    void sizes_are_written_as_the_map_shows_them();
};

void TestSizeText::sizes_are_written_as_the_map_shows_them_data()
{
    QTest::addColumn<qint64>("bytes");
    QTest::addColumn<QString>("text");
    const qint64 kb = 1024;
    const qint64 mb = kb * 1024;
    const qint64 gb = mb * 1024;
    QTest::newRow("zero") << qint64(0) << "0b";
    QTest::newRow("below a kilobyte") << qint64(1023) << "1023b";
    QTest::newRow("four kilobytes") << 4 * kb << "4KB";
    QTest::newRow("936 kilobytes") << 936 * kb << "936KB";
    QTest::newRow("1000 kilobytes") << 1000 * kb << "1000KB";
    QTest::newRow("1.3 megabytes") << qint64(1.3 * mb) << "1.3MB";
    QTest::newRow("350.6 megabytes") << qint64(350.6 * mb) << "350.6MB";
    QTest::newRow("20.7 gigabytes") << qint64(20.7 * gb) << "20.7GB";
    QTest::newRow("1.2 terabytes") << qint64(1.2 * 1024 * gb) << "1.2TB";
    QTest::newRow("just below a gigabyte") << gb - 1 << "1.0GB";
    QTest::newRow("a negative size") << qint64(-5) << "0b";
}

void TestSizeText::sizes_are_written_as_the_map_shows_them()
{
    QFETCH(qint64, bytes);
    QFETCH(QString, text);
    QCOMPARE(sizeText(bytes), text);
}

QTEST_GUILESS_MAIN(TestSizeText)
#include "test_size_text.moc"
