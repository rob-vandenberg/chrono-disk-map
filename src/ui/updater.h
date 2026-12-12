#pragma once

#include "core/release_check.h"

#include <QCryptographicHash>
#include <QFile>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <functional>

class QNetworkReply;
class QSettings;

// --- Version ------------------------------------------------------------
// updater.h 1.0.33

// --- Version history ----------------------------------------------------
// v1.0.33: Copied from Chrono IP Scanner 1.5.132 for Chrono Disk Map
// v1.5.131: cancelInstall; setupStarted, downloadStopped and installationCancelled (changelist CO)
// v1.3.111: The message and the problem are made in the language in use whenever they are read (changelist BW)
// v1.2.105: Windows (D-017): the setup as an install kind; it starts through Windows, then the program closes
// v0.0.30: Only Restart closes the program after the install (the owner, Q31)
// v0.0.29: Initial release

namespace chrono_disk_map {

// Where Settings > General keeps "Check for updates", and its default (REQUIREMENTS.md, Part A 5.1).
namespace update_settings {
inline const QString frequency = QStringLiteral("updates/frequency");
inline constexpr CheckFrequency defaultFrequency = CheckFrequency::Daily;
} // namespace update_settings

// The update (REQUIREMENTS.md, Part A section 11): it knows how this copy was installed, looks on GitHub for a newer
// release carrying that package (by itself as the setting says, or when asked), downloads it into the Downloads
// folder, checks it against GitHub's SHA-256 fingerprint, installs it through PackageKit, and starts the new version
// once this one has ended, when asked to.
class Updater : public QObject
{
    Q_OBJECT

public:
    enum class State { Idle, Checking, Current, Unreachable, NotInstalled, Available, Downloading, Downloaded, Installing, Installed };
    Q_ENUM(State)

    explicit Updater(QSettings& settings, QObject* parent = nullptr);
    ~Updater() override;

    [[nodiscard]] State state() const { return m_state; }
    // What the state says to the person; empty for an automatic check that found nothing.
    // Both in the language in use when they are read, also after a change of language.
    [[nodiscard]] QString message() const { return m_message ? m_message() : QString(); }
    // What went wrong with the last download or install; empty otherwise.
    [[nodiscard]] QString problem() const { return m_problem ? m_problem() : QString(); }
    [[nodiscard]] QString newVersion() const;
    // The new version's release notes on GitHub; empty unless it is a page of this program's own releases.
    [[nodiscard]] QString releasePage() const;
    // 0 to 1 while downloading.
    [[nodiscard]] double progress() const { return m_progress; }
    // The folder the update is saved in, as the system writes it.
    [[nodiscard]] QString downloadFolder() const;

    // The automatic checks: one shortly after the start when one is due, then a look every hour.
    void startAutomaticChecks();
    // Looks on GitHub now (the About box's Check for update), whatever the setting.
    void checkNow();
    // The offered version is not offered again by the automatic check.
    void skipThisVersion();
    // Cancel: the offer is put aside until the next check, a download under way stops.
    void putAside();
    void download();
    void stopDownload();
    // Installs the downloaded update through the system's software installer, which asks for the password.
    void install();
    // Cancel while the system installs: asks the installer to stop; nothing happens once it has gone too far.
    void cancelInstall();
    // After the install: the program closes, and the new version starts once it has ended.
    void restart();

    // How this copy was installed, from where the program runs and what the system's package records say.
    [[nodiscard]] static InstallKind detectInstallKind();
    [[nodiscard]] static InstallKind installKindFrom(const QString& programFolder, bool debRecordExists,
                                                     bool rpmRecordExists);
    // The SHA-256 fingerprint of a file, in lower-case hexadecimal; empty when it cannot be read.
    [[nodiscard]] static QString fingerprintOf(const QString& path);

    // Tests only: GitHub's answer instead of a request; how this copy counts as installed; the offered update
    // counts as downloaded to this file; the system's installer answers an install that is running.
    void answerForTests(const QByteArray& releasesJson, bool byHand);
    void setInstallKindForTests(InstallKind installKind) { m_kind = installKind; }
    void downloadedForTests(const QString& path);
    void installAnsweredForTests(bool succeeded, const QString& details);
    // Tests only: the installer ended after Cancel was accepted.
    void cancelAnsweredForTests();
    [[nodiscard]] bool restartArmedForTests() const { return m_restartAfterQuit; }

signals:
    void stateChanged();
    void progressChanged();
    // A newer version was found: by an automatic check, or by hand (the About box).
    void offered(bool byHand);
    // The update is installed and the person chose Restart: the program restarts.
    void quitRequested();
    // Windows: the setup runs; it closes the program and starts the new version itself.
    void setupStarted();
    // Stop ended the download and removed the partly downloaded file.
    void downloadStopped();
    // Cancel ended the installation: nothing was installed.
    void installationCancelled();

private:
    // A text made again in the language in use each time it is read; empty when there is none.
    using Text = std::function<QString()>;
    // A problem, when given, is what went wrong with a download or install.
    void setState(State state, const Text& message, const Text& problem = {});
    // "Chrono Disk Map 1.3.111 is available. You have version 1.3.110."
    [[nodiscard]] Text availableText() const;
    // The update was downloaded and checked.
    [[nodiscard]] Text downloadedText() const;
    void check(bool byHand);
    void answered(const QByteArray& body, bool byHand);
    void finishDownload();
    void installed(bool succeeded, const QString& details);
#ifndef Q_OS_WIN
    void watchPackageKit(const QString& transactionPath);
#endif

private slots:
    void packageKitFinished(uint exit, uint runtime);
    void packageKitError(uint code, const QString& details);

private:
    QSettings& m_settings;
    InstallKind m_kind = InstallKind::None;
    State m_state = State::Idle;
    Text m_message;
    Text m_problem;
    std::optional<Offer> m_offer;
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_reply;
    QFile m_partFile;
    QCryptographicHash m_hasher{QCryptographicHash::Sha256};
    QString m_downloadedPath;
    double m_progress = 0;
    QTimer m_hourly;
    QString m_packageKitDetails;
    QString m_transactionPath;      // the installer's transaction while it runs
    bool m_cancelRequested = false; // Cancel was accepted by the installer
    bool m_brokenOff = false;        // the download was broken off by the program, not by Stop
    bool m_restartAfterQuit = false; // start the new version once this one has ended
    bool m_checkByHand = false;      // the check under way was asked for, or joined, by hand
};

} // namespace chrono_disk_map
