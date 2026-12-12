#include "core/release_check.h"

#include <QtTest>

// --- Version ------------------------------------------------------------
// test_release_check.cpp 1.0.33

// --- Version history ----------------------------------------------------
// v1.0.33: Copied from Chrono IP Scanner 1.5.132 for Chrono Disk Map
// v1.5.131: -x64-setup.exe; Quarterly (changelist CO)
// v1.3.121: The masters' package names: -amd64.deb, -x86_64.rpm, -setup.exe (changelist CH)
// v1.3.118: The package names without the system (changelist CC)
// v1.3.117: The package names with hyphens; the Windows setup is found, the old underscore names are not (changelist CB)
// v0.0.29: Initial release

using namespace chrono_disk_map;

namespace {

const QString fingerprint = QStringLiteral("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef");

QByteArray asset(const QString& name, const QString& digest = QStringLiteral("sha256:") + fingerprint)
{
    return QStringLiteral("{\"name\":\"%1\",\"browser_download_url\":\"https://github.com/x/%1\",\"digest\":\"%2\",\"size\":1000}")
        .arg(name, digest)
        .toUtf8();
}

QByteArray release(const QString& tag, const QList<QByteArray>& assets)
{
    QByteArray files;
    for (const QByteArray& one : assets) {
        files += (files.isEmpty() ? "" : ",") + one;
    }
    return QStringLiteral("{\"tag_name\":\"%1\",\"html_url\":\"https://github.com/rob-vandenberg/chrono-disk-map/releases/tag/%1\",\"assets\":[")
               .arg(tag)
               .toUtf8()
           + files + "]}";
}

} // namespace

class TestReleaseCheck : public QObject
{
    Q_OBJECT

private slots:
    void versions_are_three_numbers_compared_number_by_number()
    {
        QCOMPARE(parseVersion(QStringLiteral("v0.0.10")), Version({0, 0, 10}));
        QVERIFY(*parseVersion(QStringLiteral("0.0.10")) > *parseVersion(QStringLiteral("0.0.9")));
        QVERIFY(!parseVersion(QStringLiteral("1.0")));
        QVERIFY(!parseVersion(QStringLiteral("1.0.x")));
        QCOMPARE(versionText({0, 1, 2}), QStringLiteral("0.1.2"));
    }

    void the_newest_release_with_this_installs_package_is_offered()
    {
        const QByteArray json = "[" + release(QStringLiteral("0.0.31"), {asset(QStringLiteral("chrono-disk-map-0.0.31-x86_64.rpm"))})
                                + "," + release(QStringLiteral("0.0.30"), {asset(QStringLiteral("chrono-disk-map-0.0.30-amd64.deb")),
                                                                           asset(QStringLiteral("chrono-disk-map-0.0.30-x86_64.rpm"))})
                                + "," + release(QStringLiteral("0.0.28"), {asset(QStringLiteral("chrono-disk-map-0.0.28-amd64.deb"))}) + "]";
        const QList<Release> releases = parseReleases(json);
        QCOMPARE(releases.size(), 3);
        const Version running{0, 0, 29};
        const auto deb = newestUpdate(releases, InstallKind::Deb, running, {});
        QVERIFY(deb);
        QCOMPARE(deb->release.version, Version({0, 0, 30}));
        QCOMPARE(deb->file.name, QStringLiteral("chrono-disk-map-0.0.30-amd64.deb"));
        QCOMPARE(deb->file.sha256, fingerprint);
        const auto rpm = newestUpdate(releases, InstallKind::Rpm, running, {});
        QVERIFY(rpm);
        QCOMPARE(rpm->release.version, Version({0, 0, 31}));
        // A skipped version is passed over; nothing newer, nothing offered; a copy not from a package, never.
        QVERIFY(!newestUpdate(releases, InstallKind::Deb, running, {0, 0, 30}));
        // Skipping 0.0.31 never brings back the older 0.0.30.
        QVERIFY(!newestUpdate(releases, InstallKind::Deb, {0, 0, 29}, {0, 0, 31}));
        QVERIFY(!newestUpdate(releases, InstallKind::Rpm, {0, 0, 31}, {}));
        QVERIFY(!newestUpdate(releases, InstallKind::None, running, {}));
    }

    void the_windows_setup_is_found_and_the_old_names_are_not()
    {
        const QByteArray json = "[" + release(QStringLiteral("1.3.122"), {asset(QStringLiteral("chrono-disk-map_1.3.122_amd64.deb")),
                                                                         asset(QStringLiteral("chrono-disk-map-1.3.122-x86_64.deb")),
                                                                         asset(QStringLiteral("chrono-disk-map_1.3.122_x86_64.rpm")),
                                                                         asset(QStringLiteral("chrono-disk-map-1.3.122-setup.exe"))})
                                + "," + release(QStringLiteral("1.3.121"), {asset(QStringLiteral("chrono-disk-map-1.3.121-amd64.deb")),
                                                                           asset(QStringLiteral("chrono-disk-map-1.3.121-x86_64.rpm")),
                                                                           asset(QStringLiteral("chrono-disk-map-1.3.121-x64-setup.exe"))})
                                + "]";
        const QList<Release> releases = parseReleases(json);
        const Version running{1, 2, 107};
        // 1.3.122 carries only names that are not the masters': none of them is taken, so 1.3.121 is offered.
        const auto setup = newestUpdate(releases, InstallKind::Setup, running, {});
        QVERIFY(setup);
        QCOMPARE(setup->file.name, QStringLiteral("chrono-disk-map-1.3.121-x64-setup.exe"));
        QCOMPARE(newestUpdate(releases, InstallKind::Deb, running, {})->file.name,
                 QStringLiteral("chrono-disk-map-1.3.121-amd64.deb"));
        QCOMPARE(newestUpdate(releases, InstallKind::Rpm, running, {})->file.name,
                 QStringLiteral("chrono-disk-map-1.3.121-x86_64.rpm"));
    }

    void a_file_without_a_proper_fingerprint_is_left_out()
    {
        const QByteArray json = "[" + release(QStringLiteral("0.0.30"),
                                              {asset(QStringLiteral("chrono-disk-map-0.0.30-amd64.deb"), QStringLiteral("")),
                                               asset(QStringLiteral("chrono-disk-map-0.0.30-x86_64.rpm"),
                                                     QStringLiteral("sha256:XYZ"))})
                                + "]";
        const QList<Release> releases = parseReleases(json);
        QCOMPARE(releases.size(), 1);
        QVERIFY(releases.first().files.isEmpty());
        QVERIFY(parseReleases("not json").isEmpty());
    }

    void an_automatic_check_is_due_as_the_setting_says()
    {
        const QDateTime now(QDate(2026, 11, 30), QTime(12, 0), QTimeZone::UTC);
        QVERIFY(isCheckDue(CheckFrequency::Daily, {}, now));
        QVERIFY(!isCheckDue(CheckFrequency::Never, {}, now));
        QVERIFY(!isCheckDue(CheckFrequency::Daily, now.addSecs(-3600), now));
        QVERIFY(isCheckDue(CheckFrequency::Daily, now.addDays(-1), now));
        QVERIFY(!isCheckDue(CheckFrequency::Weekly, now.addDays(-6), now));
        QVERIFY(isCheckDue(CheckFrequency::Weekly, now.addDays(-7), now));
        QVERIFY(!isCheckDue(CheckFrequency::Monthly, now.addDays(-20), now));
        QVERIFY(isCheckDue(CheckFrequency::Monthly, now.addMonths(-1), now));
        QVERIFY(!isCheckDue(CheckFrequency::Quarterly, now.addMonths(-2), now));
        QVERIFY(isCheckDue(CheckFrequency::Quarterly, now.addMonths(-3), now));
    }
};

QTEST_GUILESS_MAIN(TestReleaseCheck)
#include "test_release_check.moc"
