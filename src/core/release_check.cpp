#include "release_check.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// release_check.cpp 1.0.33

// --- Version history ----------------------------------------------------
// v1.0.33: Copied from Chrono IP Scanner 1.5.132 for Chrono Disk Map
// v1.5.131: Quarterly, 3 calendar months; the Windows setup ends with -x64-setup.exe (changelist CO)
// v1.3.121: The masters' package names: -amd64.deb, -x86_64.rpm, -setup.exe (changelist CH)
// v1.3.118: The package names without the system: -x86_64.deb, -x86_64.rpm, -x64-setup.exe (changelist CC)
// v1.3.117: Hyphens in the package names (-linux-x86_64.deb, -linux-x86_64.rpm, -windows-x64-setup.exe); only the
//           ending is read, so the Windows setup is found (changelist CB)
// v1.2.105: Windows (D-017): the setup as an install kind; it runs once the program has closed
// v0.0.29: Every release read: the newest above this version that carries this install's package, with its
//          SHA-256 fingerprint; when an automatic check is due
// v0.0.12: Initial release

namespace chrono_disk_map {

namespace {

constexpr int versionParts = 3;
constexpr qsizetype longestNumber = 9;
constexpr qsizetype fingerprintLength = 64;
const QString fingerprintStart = QStringLiteral("sha256:");

bool isLowerHex(const QString& text)
{
    return std::all_of(text.cbegin(), text.cend(), [](QChar character) {
        return (character >= QLatin1Char('0') && character <= QLatin1Char('9'))
               || (character >= QLatin1Char('a') && character <= QLatin1Char('f'));
    });
}

std::optional<ReleaseFile> readFile(const QJsonValue& value)
{
    if (!value.isObject()) {
        return std::nullopt;
    }
    const QJsonObject object = value.toObject();
    ReleaseFile file;
    file.name = object.value(QStringLiteral("name")).toString();
    file.address = object.value(QStringLiteral("browser_download_url")).toString();
    const QString digest = object.value(QStringLiteral("digest")).toString();
    const double size = object.value(QStringLiteral("size")).toDouble(-1);
    if (file.name.isEmpty() || !file.address.startsWith(QLatin1String("https://")) || !digest.startsWith(fingerprintStart)
        || size <= 0 || size > static_cast<double>(largestPackageBytes)) {
        return std::nullopt;
    }
    file.sha256 = digest.mid(fingerprintStart.size());
    if (file.sha256.size() != fingerprintLength || !isLowerHex(file.sha256)) {
        return std::nullopt;
    }
    file.size = static_cast<qint64>(size);
    return file;
}

} // namespace

std::optional<Version> parseVersion(const QString& text)
{
    QString clean = text.trimmed();
    if (clean.startsWith(QLatin1Char('v'))) {
        clean.remove(0, 1);
    }
    const QStringList parts = clean.split(QLatin1Char('.'));
    if (parts.size() != versionParts) {
        return std::nullopt;
    }
    Version version;
    for (const QString& part : parts) {
        bool ok = false;
        const int number = part.toInt(&ok);
        if (!ok || number < 0 || part.isEmpty() || part.size() > longestNumber) {
            return std::nullopt;
        }
        version.append(number);
    }
    return version;
}

QString versionText(const Version& version)
{
    QStringList parts;
    for (const int number : version) {
        parts << QString::number(number);
    }
    return parts.join(QLatin1Char('.'));
}

QString packageEnding(InstallKind kind)
{
    switch (kind) {
    case InstallKind::Deb:
        return QStringLiteral("-amd64.deb");
    case InstallKind::Rpm:
        return QStringLiteral("-x86_64.rpm");
    case InstallKind::Setup:
        return QStringLiteral("-x64-setup.exe");
    case InstallKind::None:
        break;
    }
    return {};
}

QList<Release> parseReleases(const QByteArray& json)
{
    QList<Release> releases;
    const QJsonDocument document = QJsonDocument::fromJson(json);
    if (!document.isArray()) {
        return releases;
    }
    for (const QJsonValue& value : document.array()) {
        if (!value.isObject()) {
            continue;
        }
        const QJsonObject object = value.toObject();
        if (object.value(QStringLiteral("draft")).toBool() || object.value(QStringLiteral("prerelease")).toBool()) {
            continue;
        }
        const auto version = parseVersion(object.value(QStringLiteral("tag_name")).toString());
        if (!version) {
            continue;
        }
        Release release;
        release.version = *version;
        release.page = object.value(QStringLiteral("html_url")).toString();
        for (const QJsonValue& asset : object.value(QStringLiteral("assets")).toArray()) {
            if (const auto file = readFile(asset)) {
                release.files.append(*file);
            }
        }
        releases.append(release);
    }
    return releases;
}

std::optional<Offer> newestUpdate(const QList<Release>& releases, InstallKind kind, const Version& running,
                                  const Version& skipped)
{
    const QString ending = packageEnding(kind);
    if (ending.isEmpty()) {
        return std::nullopt;
    }
    std::optional<Offer> best;
    for (const Release& release : releases) {
        // A skipped version, and every version below it, is passed over.
        if (release.version <= running || release.version <= skipped) {
            continue;
        }
        for (const ReleaseFile& file : release.files) {
            if (file.name.endsWith(ending)) {
                if (!best || release.version > best->release.version) {
                    best = Offer{.release = release, .file = file};
                }
                break;
            }
        }
    }
    return best;
}

bool isCheckDue(CheckFrequency frequency, const QDateTime& lastAnswered, const QDateTime& now)
{
    if (frequency == CheckFrequency::Never) {
        return false;
    }
    // Never answered, or answered "in the future" (the clock was turned back): check.
    if (!lastAnswered.isValid() || lastAnswered > now) {
        return true;
    }
    switch (frequency) {
    case CheckFrequency::Daily:
        return lastAnswered.addDays(1) <= now;
    case CheckFrequency::Weekly:
        return lastAnswered.addDays(7) <= now;
    case CheckFrequency::Monthly:
        return lastAnswered.addMonths(1) <= now;
    case CheckFrequency::Quarterly:
        return lastAnswered.addMonths(3) <= now;
    case CheckFrequency::Never:
        break;
    }
    return false;
}

} // namespace chrono_disk_map
