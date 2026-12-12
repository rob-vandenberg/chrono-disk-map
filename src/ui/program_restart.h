#include <QSettings>
#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// program_restart.h 1.0.33

// --- Version history ----------------------------------------------------
// v1.0.33: Copied from Chrono IP Scanner 1.5.132 for Chrono Disk Map
// v1.5.132: deleteEverythingCreated (changelist CP)
// v1.5.131: Initial release: the one restart of the update and the factory reset (changelist CO)

namespace chrono_disk_map {

// The program's one restart (application-requirements.md, section 11.5), for the Restart of an update and for the
// factory reset. The caller stops its busy work first; this ends the event loop at once, without asking any window
// to close. main() then calls finishRestart.
void requestRestart(bool deleteSettings);
[[nodiscard]] bool restartRequested();

// After the event loop has ended: when a restart was asked, deletes every settings file when that was asked too
// (a file that cannot be deleted is skipped), starts the helper that starts the program again once this process is
// gone, and ends this process at once. Returns only when no restart was asked.
void finishRestart(QSettings& settings);

// Deletes every settings file of the program: the settings themselves and their folder (section 12.2).
void deleteAllSettings(QSettings& settings);
// The factory reset: every settings file and the program's folder in Documents, so the program is as after its
// install (section 12.2).
void deleteEverythingCreated(QSettings& settings);

// The helper, apart from the program: what it runs, to wait at most 30 seconds for the process number to be gone
// and then start the program file. On Linux /bin/sh with its arguments; on Windows a hidden PowerShell command.
[[nodiscard]] QStringList linuxHelperArguments(qint64 processNumber, const QString& programFile);
[[nodiscard]] QString windowsHelperCommand(qint64 processNumber, const QString& programFile);

} // namespace chrono_disk_map
