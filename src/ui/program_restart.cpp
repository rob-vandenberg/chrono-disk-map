#include "program_restart.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>

#include <cstdlib>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

// --- Version ------------------------------------------------------------
// program_restart.cpp 1.0.33

// --- Version history ----------------------------------------------------
// v1.0.33: Copied from Chrono IP Scanner 1.5.132 for Chrono Disk Map, which has no folder in Documents
// v1.5.132: The factory reset deletes the Documents folder too (changelist CP)
// v1.5.131: Initial release: the one restart of the update and the factory reset (changelist CO)

namespace chrono_disk_map {

namespace {

bool asked = false;
bool deleteAsked = false;

// Looks every 0.2 seconds, 150 times: at most 30 seconds.
const QString linuxScript = QStringLiteral(
    "i=0; while kill -0 \"$1\" 2>/dev/null; do i=$((i+1)); [ \"$i\" -gt 150 ] && break; sleep 0.2; done; exec \"$2\"");

// The installed program on Linux; the copy that runs otherwise.
QString programToStart()
{
#ifndef Q_OS_WIN
    const QString installed = QStringLiteral("/opt/chrono-disk-map/chrono-disk-map");
    if (QFileInfo(QCoreApplication::applicationDirPath()) == QFileInfo(QStringLiteral("/opt/chrono-disk-map"))) {
        return installed;
    }
#endif
    return QCoreApplication::applicationFilePath();
}

void startHelper()
{
    const qint64 processNumber = QCoreApplication::applicationPid();
#ifdef Q_OS_WIN
    QProcess helper;
    helper.setProgram(QStringLiteral("powershell.exe"));
    helper.setNativeArguments(QStringLiteral("-NoProfile -NonInteractive -WindowStyle Hidden -Command \"%1\"")
                                  .arg(windowsHelperCommand(processNumber, programToStart())));
    // Hidden and in its own group, never DETACHED_PROCESS: PowerShell started that way ends at once (section 11.8,
    // mistake 2).
    helper.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* arguments) {
        arguments->flags &= ~static_cast<DWORD>(DETACHED_PROCESS | CREATE_NEW_CONSOLE);
        arguments->flags |= CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP;
    });
    helper.startDetached();
#else
    // Qt starts a detached process in a session of its own, so it outlives this process.
    QProcess::startDetached(QStringLiteral("/bin/sh"), linuxHelperArguments(processNumber, programToStart()));
#endif
}

} // namespace

void requestRestart(bool deleteSettings)
{
    asked = true;
    deleteAsked = deleteAsked || deleteSettings;
    // At once: no window is asked to close, so none can ask a question or keep the program alive.
    QCoreApplication::exit(0);
}

bool restartRequested()
{
    return asked;
}

void deleteAllSettings(QSettings& settings)
{
    const QString file = settings.fileName();
    settings.clear();
    settings.sync();
    if (settings.format() == QSettings::NativeFormat && !QFileInfo(file).isAbsolute()) {
        // The Windows registry: clear() removed every value.
        return;
    }
    // The settings file lives in the program's own folder (~/.config/chrono-disk-map): the whole folder goes,
    // with whatever else the program kept there. What cannot be deleted is skipped.
    const QFileInfo info(file);
    QDir folder = info.absoluteDir();
    if (folder.dirName() == QCoreApplication::organizationName()) {
        folder.removeRecursively();
    } else {
        QFile::remove(file);
    }
}

void deleteEverythingCreated(QSettings& settings)
{
    // As right after the install (application-requirements.md 12.2): Chrono Disk Map keeps everything it creates in
    // its settings folder. Snapshots and exports the person saved elsewhere, and downloaded updates, stay.
    deleteAllSettings(settings);
}

void finishRestart(QSettings& settings)
{
    if (!asked) {
        return;
    }
    if (deleteAsked) {
        deleteEverythingCreated(settings);
    } else {
        settings.sync();
    }
    startHelper();
    // At once, so no thread can hold the process.
    std::_Exit(0);
}

QStringList linuxHelperArguments(qint64 processNumber, const QString& programFile)
{
    return {QStringLiteral("-c"), linuxScript, QStringLiteral("chrono-disk-map-restart"),
            QString::number(processNumber), programFile};
}

QString windowsHelperCommand(qint64 processNumber, const QString& programFile)
{
    QString quoted = programFile;
    quoted.replace(QLatin1Char('\''), QStringLiteral("''"));
    return QStringLiteral("Wait-Process -Id %1 -Timeout 30 -ErrorAction SilentlyContinue; Start-Process '%2'")
        .arg(processNumber)
        .arg(quoted);
}

} // namespace chrono_disk_map
