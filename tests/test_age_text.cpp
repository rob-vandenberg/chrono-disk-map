#include "core/age_text.h"
#include "core/us_english.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_age_text.cpp 1.0.29

// --- Version history ----------------------------------------------------
// v1.0.29: US English installed, as in the program, for the plural forms
// v0.0.9: Initial release: the ages of the tooltip (SPECIFICATION.md 5.3.2)

class TestAgeText : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void ages_are_written_in_words();
};

void TestAgeText::initTestCase()
{
    installUsEnglish();  // the plural forms, as the program has them
}

void TestAgeText::ages_are_written_in_words()
{
    QCOMPARE(ageText(5), QStringLiteral("just now"));
    QCOMPARE(ageText(5 * 60), QStringLiteral("5 minutes ago"));
    QCOMPARE(ageText(3600), QStringLiteral("1 hour ago"));
    QCOMPARE(ageText(2 * 24 * 3600 + 100), QStringLiteral("2 days ago"));
    QCOMPARE(ageText(3LL * 365 * 24 * 3600), QStringLiteral("3 years ago"));
    QCOMPARE(ageText(-50), QStringLiteral("just now"));  // a clock set back
}

QTEST_GUILESS_MAIN(TestAgeText)
#include "test_age_text.moc"
