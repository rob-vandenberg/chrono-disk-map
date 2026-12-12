#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QUrl>

#include <optional>

// --- Version ------------------------------------------------------------
// release_check.h 1.0.33

// --- Version history ----------------------------------------------------
// v1.0.33: Copied from Chrono IP Scanner 1.5.132 for Chrono Disk Map
// v1.5.131: Quarterly (changelist CO)
// v1.2.105: Windows (D-017): the setup as an install kind; it runs once the program has closed
// v0.0.29: Every release read: the newest above this version that carries this install's package, with its
//          SHA-256 fingerprint; when an automatic check is due
// v0.0.12: Initial release

// What the update check decides (REQUIREMENTS.md, Part A section 11), with no network of its own: GitHub's list of
// releases is read, and the newest release above this version that carries this install's package is found.
namespace chrono_disk_map {

// The program's page on GitHub (REQUIREMENTS.md, B3.6, B12).
inline const QUrl repositoryPage(QStringLiteral("https://github.com/rob-vandenberg/chrono-disk-map"));
// Where GitHub lists the releases.
inline const QUrl releasesQuestion(
    QStringLiteral("https://api.github.com/repos/rob-vandenberg/chrono-disk-map/releases?per_page=30"));
// Where the release pages start; a page anywhere else is never offered as the release notes.
inline const QString releasePagesStart(QStringLiteral("https://github.com/rob-vandenberg/chrono-disk-map/releases/"));

using Version = QList<int>;

// "1.2.3" (a leading "v" allowed); nothing when it is not three numbers.
[[nodiscard]] std::optional<Version> parseVersion(const QString& text);
[[nodiscard]] QString versionText(const Version& version);

// How this copy was installed; it is updated by that package only.
enum class InstallKind { None, Deb, Rpm, Setup };

// The ending of this install's package file in a release.
[[nodiscard]] QString packageEnding(InstallKind kind);

struct ReleaseFile
{
    QString name{};
    QString address{}; // where it is downloaded from
    QString sha256{};  // GitHub's fingerprint, 64 lower-case hexadecimal characters
    qint64 size = 0;
};

struct Release
{
    Version version{};
    QString page{}; // the release's page on GitHub
    QList<ReleaseFile> files{};
};

inline constexpr qint64 largestPackageBytes = 1024LL * 1024 * 1024;

// GitHub's list of releases. Anything of the wrong shape is left out, never guessed at; a file without a SHA-256
// fingerprint is left out too.
[[nodiscard]] QList<Release> parseReleases(const QByteArray& json);

struct Offer
{
    Release release{};
    ReleaseFile file{};
};

// The newest release above the running version and above the skipped version that carries this install's package.
[[nodiscard]] std::optional<Offer> newestUpdate(const QList<Release>& releases, InstallKind kind, const Version& running,
                                                const Version& skipped);

// Settings > General, "Check for updates"; the numbers are what the settings file keeps.
// The stored numbers stay as they were; Quarterly came later and stands before Never in the list.
enum class CheckFrequency { Daily = 0, Weekly = 1, Monthly = 2, Never = 3, Quarterly = 4 };

// Whether an automatic check is due: never when it is off, always when no check was ever answered.
[[nodiscard]] bool isCheckDue(CheckFrequency frequency, const QDateTime& lastAnswered, const QDateTime& now);

} // namespace chrono_disk_map
