#include "updater.h"

#include "core/version.h"

#include <QCoreApplication>
#include <QDateTime>
#ifndef Q_OS_WIN
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>
#endif
#include <QDesktopServices>
#include <QUrl>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>

// --- Version ------------------------------------------------------------
// updater.cpp 1.0.33

// --- Version history ----------------------------------------------------
// v1.0.33: Copied from Chrono IP Scanner 1.5.132 for Chrono Disk Map
// v1.5.131: The texts of application-requirements.md 11.7, none names the program; Stop and Cancel say so in a box
//           of their own; a later check brings Update complete back; the restart is the program's one (changelist CO)
// v1.3.111: The messages are made in the language in use whenever they are read (changelist BW)
// v1.2.105: Windows (D-017): the setup as an install kind; it starts through Windows, then the program closes
// v0.0.30: Only Restart closes the program after the install (the owner, Q31)
// v0.0.29: Initial release

namespace chrono_disk_map {

namespace {

const QString lastAnsweredKey = QStringLiteral("updates/last-answered");
const QString skippedKey = QStringLiteral("updates/skipped");
constexpr qint64 largestAnswerBytes = 4 * 1024 * 1024;
constexpr int hourMilliseconds = 60 * 60 * 1000;
constexpr int firstCheckMilliseconds = 10 * 1000;
constexpr int waitMilliseconds = 30 * 1000;
constexpr int rpmQueryMilliseconds = 5000;
constexpr uint packageKitSuccess = 1;

const QString packageKit = QStringLiteral("org.freedesktop.PackageKit");
const QString programFolder = QStringLiteral("/opt/chrono-disk-map");


QNetworkRequest githubRequest(const QUrl& address)
{
    QNetworkRequest request(address);
    // Nothing about the person: the program's name and version only (Part A 11.7).
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Chrono-Disk-Map/%1").arg(programVersion()));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setTransferTimeout(waitMilliseconds);
    return request;
}

CheckFrequency frequencyIn(const QSettings& settings)
{
    const int kept = settings.value(update_settings::frequency, static_cast<int>(update_settings::defaultFrequency)).toInt();
    // A number the program does not know gives the default.
    if (kept < static_cast<int>(CheckFrequency::Daily) || kept > static_cast<int>(CheckFrequency::Quarterly)) {
        return update_settings::defaultFrequency;
    }
    return static_cast<CheckFrequency>(kept);
}

} // namespace

Updater::Updater(QSettings& settings, QObject* parent)
    : QObject(parent)
    , m_settings(settings)
    , m_kind(detectInstallKind())
{
    m_hourly.setInterval(hourMilliseconds);
    connect(&m_hourly, &QTimer::timeout, this, [this] { check(false); });
}

Updater::~Updater()
{
    if (m_reply) {
        m_reply->abort();
    }
}

QString Updater::newVersion() const
{
    return m_offer ? versionText(m_offer->release.version) : QString();
}

QString Updater::releasePage() const
{
    const QString page = m_offer ? m_offer->release.page : QString();
    return page.startsWith(releasePagesStart) ? page : QString();
}

QString Updater::downloadFolder() const
{
    return m_downloadedPath.isEmpty() ? QString() : QDir::toNativeSeparators(QFileInfo(m_downloadedPath).absolutePath());
}

void Updater::startAutomaticChecks()
{
    QTimer::singleShot(firstCheckMilliseconds, this, [this] { check(false); });
    m_hourly.start();
}

void Updater::checkNow()
{
    check(true);
}

Updater::Text Updater::availableText() const
{
    return [this] { return tr("Version %1 is available. You have version %2.").arg(newVersion(), programVersion()); };
}

Updater::Text Updater::downloadedText() const
{
    return [this] {
        return tr("Version %1 was downloaded and verified.").arg(newVersion());
    };
}

void Updater::setState(State state, const Text& message, const Text& problem)
{
    m_state = state;
    m_message = message;
    m_problem = problem;
    emit stateChanged();
}

void Updater::check(bool byHand)
{
    if (m_state == State::Checking) {
        // An automatic check is under way: asked for by hand, its answer is shown as a check by hand.
        if (byHand && !m_checkByHand) {
            m_checkByHand = true;
            setState(State::Checking, [] { return tr("Looking for a newer version…"); });
        }
        return;
    }
    // Installed and not restarted yet: every later check, by hand or automatic, brings the last dialog back with
    // Restart, without downloading again (application-requirements.md, section 11.4 step 4).
    if (m_state == State::Installed) {
        emit offered(byHand);
        return;
    }
    if (m_state == State::Available || m_state == State::Downloading || m_state == State::Downloaded
        || m_state == State::Installing) {
        // An update found earlier waits: asked for by hand, it comes forward again.
        if (byHand) {
            emit offered(true);
        }
        return;
    }
    if (m_kind == InstallKind::None) {
        // Part A 11.3.3: never updated this way, and it says so when asked.
        if (byHand) {
            setState(State::NotInstalled, [] {
                return tr("This copy was not installed from a package, so it cannot update itself. It is version %1.")
                    .arg(programVersion());
            });
        }
        return;
    }
    if (!byHand
        && !isCheckDue(frequencyIn(m_settings), m_settings.value(lastAnsweredKey).toDateTime(),
                       QDateTime::currentDateTimeUtc())) {
        return;
    }
    m_checkByHand = byHand;
    setState(State::Checking, byHand ? Text([] { return tr("Looking for a newer version…"); }) : Text());
    QNetworkReply* answer = m_network.get(githubRequest(releasesQuestion));
    m_reply = answer;
    connect(answer, &QNetworkReply::finished, this, [this, answer] {
        answer->deleteLater();
        const bool asked = m_checkByHand;
        const QByteArray body = answer->read(largestAnswerBytes + 1);
        const int status = answer->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        // Not GitHub's list of releases (a network's sign-in page, for one) counts as not reached.
        const bool list = QJsonDocument::fromJson(body).isArray();
        if (answer->error() != QNetworkReply::NoError || body.size() > largestAnswerBytes || !list) {
            // An automatic check says nothing and is tried again later.
            const Text why = [status] {
                return status >= 400 ? tr("GitHub did not answer the question (error %1). Try again later.").arg(status)
                       : status > 0  ? tr("GitHub could not be reached: the answer was not GitHub's. Try again later.")
                                     : tr("GitHub could not be reached. Is this computer connected to the internet?");
            };
            setState(asked ? State::Unreachable : State::Idle, asked ? why : Text());
            return;
        }
        answered(body, asked);
    });
}

void Updater::answered(const QByteArray& body, bool byHand)
{
    m_settings.setValue(lastAnsweredKey, QDateTime::currentDateTimeUtc());
    const Version running = parseVersion(programVersion()).value_or(Version{0, 0, 0});
    const Version skipped = parseVersion(m_settings.value(skippedKey).toString()).value_or(Version{});
    // A skipped version is only kept from the automatic check (Part A 11.4.3).
    m_offer = newestUpdate(parseReleases(body), m_kind, running, byHand ? Version{} : skipped);
    if (m_offer) {
        setState(State::Available, availableText());
        emit offered(byHand);
    } else {
        setState(byHand ? State::Current : State::Idle,
                 byHand ? Text([] { return tr("You have the newest version, %1.").arg(programVersion()); }) : Text());
    }
}

void Updater::answerForTests(const QByteArray& releasesJson, bool byHand)
{
    answered(releasesJson, byHand);
}

void Updater::skipThisVersion()
{
    if (m_offer) {
        m_settings.setValue(skippedKey, newVersion());
    }
    putAside();
}

void Updater::putAside()
{
    if (m_state == State::Installing || m_state == State::Installed) {
        return;
    }
    stopDownload();
    m_offer.reset();
    setState(State::Idle, {});
}

void Updater::download()
{
    if (!m_offer || (m_state != State::Available && m_state != State::Downloaded)) {
        return;
    }
    QString folder = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (folder.isEmpty()) {
        folder = QDir::homePath();
    }
    QDir().mkpath(folder);
    m_downloadedPath = QDir(folder).filePath(m_offer->file.name);
    m_partFile.setFileName(m_downloadedPath + QStringLiteral(".part"));
    if (!m_partFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        const QString shown = QDir::toNativeSeparators(folder);
        setState(State::Available, m_message,
                 [shown] { return tr("The update could not be saved in %1. Choose Update to try again.").arg(shown); });
        return;
    }
    m_hasher.reset();
    m_brokenOff = false;
    m_progress = 0;
    emit progressChanged();
    setState(State::Downloading, [this] { return tr("Downloading version %1").arg(newVersion()); });

    QNetworkReply* file = m_network.get(githubRequest(QUrl(m_offer->file.address)));
    m_reply = file;
    connect(file, &QNetworkReply::readyRead, this, [this, file] {
        if (!m_offer) {
            return; // put aside (Cancel) while the download ran
        }
        const QByteArray chunk = file->readAll();
        if (m_partFile.pos() + chunk.size() > m_offer->file.size || m_partFile.write(chunk) != chunk.size()) {
            m_brokenOff = true; // larger than GitHub said, or the disk is full
            file->abort();
            return;
        }
        m_hasher.addData(chunk);
        m_progress = static_cast<double>(m_partFile.pos()) / static_cast<double>(m_offer->file.size);
        emit progressChanged();
    });
    connect(file, &QNetworkReply::finished, this, &Updater::finishDownload);
}

void Updater::stopDownload()
{
    if (m_reply && m_state == State::Downloading) {
        m_reply->abort();
    }
}

void Updater::finishDownload()
{
    auto* file = qobject_cast<QNetworkReply*>(sender());
    if (file == nullptr) {
        return;
    }
    file->deleteLater();
    if (!m_offer) {
        m_partFile.close();
        QFile::remove(m_partFile.fileName());
        return; // put aside (Cancel) while the download ran
    }
    const bool stopped = file->error() == QNetworkReply::OperationCanceledError && !m_brokenOff;
    const bool complete = file->error() == QNetworkReply::NoError && m_partFile.pos() == m_offer->file.size;
    m_partFile.close();
    const Text offered = availableText();
    if (!complete) {
        QFile::remove(m_partFile.fileName());
        // Stop: the partly downloaded file is gone, the dialog box closes and says so in a box of its own (section
        // 11.4 step 2); the offer stays for a later check by hand.
        if (stopped) {
            setState(State::Available, offered);
            emit downloadStopped();
            return;
        }
        // The offer stays: Update can be tried again.
        const Text problem = [brokenOff = m_brokenOff] {
            return brokenOff ? tr("The download did not complete: the update could not be written, so check the free "
                                  "space in your Downloads folder. Nothing was installed. Choose Update to try again.")
                             : tr("The download did not complete. Nothing was installed. Choose Update to try again.");
        };
        setState(State::Available, offered, problem);
        return;
    }
    // Part A 11.5.2: a file that does not match is never kept or installed.
    if (QString::fromLatin1(m_hasher.result().toHex()) != m_offer->file.sha256) {
        QFile::remove(m_partFile.fileName());
        setState(State::Available, offered, [] {
            return tr("The downloaded file does not match GitHub's fingerprint, so it was not kept and nothing was "
                      "installed.");
        });
        return;
    }
    QFile::remove(m_downloadedPath);
    if (!QFile::rename(m_partFile.fileName(), m_downloadedPath)) {
        QFile::remove(m_partFile.fileName());
        setState(State::Available, offered,
                 [] { return tr("The update could not be saved. Nothing was installed. Choose Update to try again."); });
        return;
    }
    m_progress = 1;
    emit progressChanged();
    setState(State::Downloaded, downloadedText());
}

void Updater::downloadedForTests(const QString& path)
{
    m_downloadedPath = path;
    setState(State::Downloaded, {});
}

void Updater::install()
{
    if (m_state != State::Downloaded || !m_offer) {
        return;
    }
    // Still exactly the file that was checked.
    if (fingerprintOf(m_downloadedPath) != m_offer->file.sha256) {
        setState(State::Available, availableText(), [] {
            return tr("The update has changed since it was checked, so it was not installed. Choose Update to "
                      "download it again.");
        });
        return;
    }
#ifdef Q_OS_WIN
    // Windows (Part A 11.6.2, D-017): the setup starts through Windows itself, which asks for an administrator where
    // needed; then the program closes, and the setup starts the new version. A setup that does not start leaves the
    // program running, with the checked file kept.
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(m_downloadedPath))) {
        setState(State::Downloaded, m_message, [] {
            return tr("The setup could not be started. It is still in its folder; choose Install to try again.");
        });
        return;
    }
    // The setup closes the program, installs and starts the new version itself: no helper (section 11.5 item 2.5).
    setState(State::Installing, [this] { return tr("Installing version %1.").arg(newVersion()); });
    emit setupStarted();
#else
    QDBusInterface service(packageKit, QStringLiteral("/org/freedesktop/PackageKit"), packageKit,
                           QDBusConnection::systemBus());
    const QDBusReply<QDBusObjectPath> transaction = service.call(QStringLiteral("CreateTransaction"));
    if (!transaction.isValid()) {
        // The checked file stays: Install can be tried again without a new download.
        setState(State::Downloaded, m_message, [error = transaction.error().message()] {
            return tr("This system's software installer could not be reached: %1. Choose Install to try again.")
                .arg(error);
        });
        return;
    }
    const QString path = transaction.value().path();
    watchPackageKit(path);
    QDBusInterface work(packageKit, path, packageKit + QStringLiteral(".Transaction"), QDBusConnection::systemBus());
    work.call(QStringLiteral("SetHints"), QStringList{QStringLiteral("interactive=true")});
    m_packageKitDetails.clear();
    m_transactionPath = path;
    m_cancelRequested = false;
    setState(State::Installing, [this] { return tr("Installing version %1.").arg(newVersion()); });
    // The installer reports the outcome with its Finished signal; a request it refuses outright is answered with an
    // error instead, which ends it too.
    auto* call = new QDBusPendingCallWatcher(
        work.asyncCall(QStringLiteral("InstallFiles"), quint64(0), QStringList{m_downloadedPath}), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher* answer) {
        answer->deleteLater();
        const QDBusPendingReply<> reply = *answer;
        if (reply.isError()) {
            installed(false, reply.error().message());
        }
    });
#endif
}

#ifndef Q_OS_WIN
void Updater::watchPackageKit(const QString& transactionPath)
{
    const QString interface = packageKit + QStringLiteral(".Transaction");
    QDBusConnection::systemBus().connect(packageKit, transactionPath, interface, QStringLiteral("Finished"), this,
                                         SLOT(packageKitFinished(uint, uint)));
    QDBusConnection::systemBus().connect(packageKit, transactionPath, interface, QStringLiteral("ErrorCode"), this,
                                         SLOT(packageKitError(uint, QString)));
}
#endif

void Updater::packageKitError(uint code, const QString& details)
{
    Q_UNUSED(code);
    m_packageKitDetails = details;
}

void Updater::packageKitFinished(uint exit, uint runtime)
{
    Q_UNUSED(runtime);
    installed(exit == packageKitSuccess, m_packageKitDetails);
}

void Updater::installAnsweredForTests(bool succeeded, const QString& details)
{
    m_state = State::Installing;
    installed(succeeded, details);
}

void Updater::installed(bool succeeded, const QString& details)
{
    if (m_state != State::Installing) {
        return;
    }
    m_transactionPath.clear();
    if (!succeeded && m_cancelRequested) {
        // Cancel: nothing installed, the dialog box closes and says so in a box of its own (section 11.4 step 3).
        m_cancelRequested = false;
        setState(State::Downloaded, downloadedText());
        emit installationCancelled();
        return;
    }
    if (!succeeded) {
        // A cancelled password question is a normal event: the checked file stays, and Install is offered again.
        setState(State::Downloaded, downloadedText(), [details] {
            return details.isEmpty() ? tr("The update was not installed. Choose Install to try again.")
                                     : tr("The update was not installed: %1. Choose Install to try again.").arg(details);
        });
        return;
    }
    setState(State::Installed,
             [this] { return tr("Version %1 has been installed.\nRestart to use the new version.").arg(newVersion()); });
}

void Updater::cancelInstall()
{
    if (m_state != State::Installing || m_transactionPath.isEmpty()) {
        return;
    }
#ifndef Q_OS_WIN
    // PackageKit refuses once the installation has gone too far: then Cancel does nothing (section 11.4 step 3).
    QDBusInterface work(packageKit, m_transactionPath, packageKit + QStringLiteral(".Transaction"),
                        QDBusConnection::systemBus());
    const QDBusMessage answer = work.call(QStringLiteral("Cancel"));
    if (answer.type() != QDBusMessage::ErrorMessage) {
        m_cancelRequested = true;
    }
#endif
}

void Updater::cancelAnsweredForTests()
{
    m_state = State::Installing;
    m_cancelRequested = true;
    m_transactionPath = QStringLiteral("/tests");
    installed(false, {});
}

void Updater::restart()
{
    if (m_state != State::Installed) {
        return;
    }
    m_restartAfterQuit = true;
    emit quitRequested();
}

InstallKind Updater::installKindFrom(const QString& folder, bool debRecordExists, bool rpmRecordExists)
{
    // Only the packaged program, never a build in a project folder.
    if (QDir::cleanPath(folder) != programFolder) {
        return InstallKind::None;
    }
    if (debRecordExists) {
        return InstallKind::Deb;
    }
    return rpmRecordExists ? InstallKind::Rpm : InstallKind::None;
}

InstallKind Updater::detectInstallKind()
{
    const QString folder = QCoreApplication::applicationDirPath();
#ifdef Q_OS_WIN
    // Windows (D-017): installed by the setup when its uninstaller stands beside the program.
    return QFileInfo::exists(folder + QStringLiteral("/unins000.exe")) ? InstallKind::Setup : InstallKind::None;
#else
    if (QDir::cleanPath(folder) != programFolder) {
        return InstallKind::None;
    }
    const bool deb = QFileInfo::exists(QStringLiteral("/var/lib/dpkg/info/chrono-disk-map.list"));
    bool rpm = false;
    if (!deb) {
        QProcess query;
        query.start(QStringLiteral("rpm"), {QStringLiteral("-q"), QStringLiteral("--quiet"), QStringLiteral("chrono-disk-map")});
        rpm = query.waitForFinished(rpmQueryMilliseconds) && query.exitStatus() == QProcess::NormalExit
              && query.exitCode() == 0;
    }
    return installKindFrom(folder, deb, rpm);
#endif
}

QString Updater::fingerprintOf(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file)) {
        return {};
    }
    return QString::fromLatin1(hash.result().toHex());
}

} // namespace chrono_disk_map
