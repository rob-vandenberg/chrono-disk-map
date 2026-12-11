#include "core/launcher.h"

#include "core/desktop_entry.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTextStream>

// --- Version ------------------------------------------------------------
// launcher.cpp 0.1.16

// --- Version history ----------------------------------------------------
// v0.1.16: Initial release

namespace {

bool startDetached(const QStringList& command, const QString& folder)
{
    if (command.isEmpty())
        return false;
    QProcess process;
    process.setProgram(command.first());
    process.setArguments(command.mid(1));
    process.setWorkingDirectory(folder);
    return process.startDetached();
}

// The value of a key in KDE's kdeglobals, [General]
QString kdeGeneralSetting(const QString& key)
{
    QString home = qEnvironmentVariable("XDG_CONFIG_HOME");
    if (home.isEmpty())
        home = QDir::homePath() + QStringLiteral("/.config");
    DesktopFile globals;
    if (!globals.read(home + QStringLiteral("/kdeglobals")))
        return {};
    return globals.value(QStringLiteral("General"), key);
}

QString folderOf(const QString& path)
{
    const QFileInfo info(path);
    return info.isDir() ? info.absoluteFilePath() : info.absolutePath();
}

}

QStringList terminalCommand()
{
    const QStringList chosen = splitExecLine(kdeGeneralSetting(QStringLiteral("TerminalApplication")));
    if (!chosen.isEmpty() && programExists(chosen.first()))
        return chosen;
    for (const char* program : {"konsole", "gnome-terminal", "xfce4-terminal", "xterm"})
        if (programExists(QLatin1String(program)))
            return {QLatin1String(program)};
    return {};
}

bool openTerminalIn(const QString& folder)
{
    // Every terminal opens in the folder it is started in
    return startDetached(terminalCommand(), folder);
}

bool launchApplication(const Application& application, const QString& path)
{
    QStringList command = expandExecLine(application.exec, path, application.name, application.icon, application.path);
    if (application.terminal) {
        QStringList terminal = terminalCommand();
        if (terminal.isEmpty())
            return false;
        // The rest of the line runs in the terminal: "--" for gnome-terminal, "-x" for xfce4-terminal, "-e" for
        // konsole and xterm
        const QString program = QFileInfo(terminal.first()).fileName();
        terminal << (program == QStringLiteral("gnome-terminal")   ? QStringLiteral("--")
                     : program == QStringLiteral("xfce4-terminal") ? QStringLiteral("-x")
                                                                   : QStringLiteral("-e"));
        command = terminal + command;
    }
    return startDetached(command, folderOf(path));
}

bool launchServiceAction(const ServiceAction& action, const QString& path)
{
    return startDetached(expandExecLine(action.exec, path, action.name, action.icon, action.file), folderOf(path));
}

ArchiveTool archiveTool()
{
    if (programExists(QStringLiteral("ark")))
        return ArchiveTool::ark;
    if (programExists(QStringLiteral("file-roller")))
        return ArchiveTool::fileRoller;
    return ArchiveTool::none;
}

bool isArchive(const QString& mimeTypeName)
{
    static const QStringList archives{
        QStringLiteral("application/zip"), QStringLiteral("application/x-tar"),
        QStringLiteral("application/x-compressed-tar"), QStringLiteral("application/x-bzip-compressed-tar"),
        QStringLiteral("application/x-bzip2-compressed-tar"), QStringLiteral("application/x-xz-compressed-tar"),
        QStringLiteral("application/x-zstd-compressed-tar"), QStringLiteral("application/x-7z-compressed"),
        QStringLiteral("application/vnd.rar"), QStringLiteral("application/x-rar"),
        QStringLiteral("application/gzip"), QStringLiteral("application/x-bzip2"), QStringLiteral("application/x-xz"),
        QStringLiteral("application/zstd"), QStringLiteral("application/x-lzma"),
        QStringLiteral("application/x-compressed-tar"), QStringLiteral("application/java-archive"),
        QStringLiteral("application/vnd.debian.binary-package"), QStringLiteral("application/x-rpm"),
        QStringLiteral("application/x-iso9660-image"), QStringLiteral("application/x-cpio")};
    return archives.contains(mimeTypeName);
}

bool compress(ArchiveTool tool, const QString& path, const QString& suffix)
{
    const QString folder = QFileInfo(path).absolutePath();
    if (tool == ArchiveTool::ark)  // the archive is named after the element, next to it
        return startDetached({QStringLiteral("ark"), QStringLiteral("--changetofirstpath"), QStringLiteral("--add"),
                              QStringLiteral("--autofilename"), suffix, path},
                             folder);
    if (tool == ArchiveTool::fileRoller)  // File Roller asks for the archive's name and kind itself
        return startDetached({QStringLiteral("file-roller"), QStringLiteral("--add"), path}, folder);
    return false;
}

bool extractHere(ArchiveTool tool, const QString& path)
{
    const QString folder = QFileInfo(path).absolutePath();
    if (tool == ArchiveTool::ark)
        return startDetached({QStringLiteral("ark"), QStringLiteral("--batch"), QStringLiteral("--autosubfolder"),
                              QStringLiteral("--destination"), folder, path},
                             folder);
    if (tool == ArchiveTool::fileRoller)
        return startDetached({QStringLiteral("file-roller"), QStringLiteral("--extract-here"), path}, folder);
    return false;
}

QList<QPair<QString, QString>> reachableDevices()
{
    QList<QPair<QString, QString>> devices;
    if (!programExists(QStringLiteral("kdeconnect-cli")))
        return devices;
    QProcess process;
    process.start(QStringLiteral("kdeconnect-cli"), {QStringLiteral("--list-available"),
                                                     QStringLiteral("--id-name-only")});
    // A short wait: the menu must not hang when KDE Connect does not answer
    if (!process.waitForFinished(1500)) {
        process.kill();
        process.waitForFinished(500);
        return devices;
    }
    return parseDevices(process.readAllStandardOutput());
}

QStringList reachableDevicesCommand()
{
    return {QStringLiteral("kdeconnect-cli"), QStringLiteral("--list-available"), QStringLiteral("--id-name-only")};
}

QList<QPair<QString, QString>> parseDevices(const QByteArray& output)
{
    // One device a line: its id, a space, its name
    QList<QPair<QString, QString>> devices;
    for (const QString& line : QString::fromUtf8(output).split(QLatin1Char('\n'))) {
        const qsizetype space = line.indexOf(QLatin1Char(' '));
        if (space > 0)
            devices.append({line.left(space), line.mid(space + 1).trimmed()});
    }
    return devices;
}

bool sendToDevice(const QString& deviceId, const QString& path)
{
    return startDetached({QStringLiteral("kdeconnect-cli"), QStringLiteral("--device"), deviceId,
                          QStringLiteral("--share"), path},
                         QFileInfo(path).absolutePath());
}
