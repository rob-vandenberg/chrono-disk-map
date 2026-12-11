#pragma once

#include <QHash>
#include <QString>
#include <QStringList>

// --- Version ------------------------------------------------------------
// desktop_entry.h 0.1.16

// --- Version history ----------------------------------------------------
// v0.1.16: Initial release

// A file in the format of the desktop entries (freedesktop.org): groups such as [Desktop Entry] holding keys, and
// the names in the language of the person.
class DesktopFile
{
public:
    // Reads a file; false when it cannot be read
    bool read(const QString& path);
    bool hasGroup(const QString& group) const { return m_groups.contains(group); }
    // A key's value as written, with the escapes \s \n \t \r \\ undone
    QString value(const QString& group, const QString& key) const;
    // A key in the language of the person (Name[nl_NL], Name[nl], Name), as the format describes
    QString localValue(const QString& group, const QString& key) const;
    // A list key ("a;b;c;"), without empty parts
    QStringList list(const QString& group, const QString& key, QChar separator = QLatin1Char(';')) const;
    QString path() const { return m_path; }

private:
    QString m_path;
    QHash<QString, QHash<QString, QString>> m_groups;
};

// The words of an Exec line, with its quoting undone (the Exec key of the desktop entry format); empty when the
// line is not written correctly
QStringList splitExecLine(const QString& exec);

// The words of an Exec line with its field codes filled in for one file: %f %F (the path), %u %U (its address),
// %i (the icon), %c (the name), %k (the desktop file); the deprecated codes go
QStringList expandExecLine(const QString& exec, const QString& filePath, const QString& name, const QString& icon,
                           const QString& desktopFile);

// Whether a program named in an Exec or TryExec line can be found (an absolute path, or in PATH)
bool programExists(const QString& program);

// The folders of XDG_DATA_HOME and XDG_DATA_DIRS, the person's own first
QStringList dataFolders();
