#include "core/desktop_entry.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QStandardPaths>
#include <QTextStream>
#include <QUrl>

// --- Version ------------------------------------------------------------
// desktop_entry.cpp 0.1.16

// --- Version history ----------------------------------------------------
// v0.1.16: Initial release

namespace {

QString unescape(const QString& text)
{
    QString result;
    result.reserve(text.size());
    for (qsizetype index = 0; index < text.size(); ++index) {
        const QChar c = text[index];
        if (c != QLatin1Char('\\') || index + 1 >= text.size()) {
            result += c;
            continue;
        }
        const QChar next = text[++index];
        if (next == QLatin1Char('s'))
            result += QLatin1Char(' ');
        else if (next == QLatin1Char('n'))
            result += QLatin1Char('\n');
        else if (next == QLatin1Char('t'))
            result += QLatin1Char('\t');
        else if (next == QLatin1Char('r'))
            result += QLatin1Char('\r');
        else if (next == QLatin1Char('\\'))
            result += QLatin1Char('\\');
        else  // "\;" in a list and other escapes stay for the reader of the value
            result += QLatin1Char('\\') + next;
    }
    return result;
}

}

bool DesktopFile::read(const QString& path)
{
    m_path = path;
    m_groups.clear();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;
    QTextStream in(&file);
    QString group;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
            continue;
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
            group = line.mid(1, line.size() - 2);
            m_groups[group];
            continue;
        }
        const qsizetype equals = line.indexOf(QLatin1Char('='));
        if (equals <= 0 || group.isEmpty())
            continue;
        // The first of a key counts, as the format asks
        const QString key = line.left(equals).trimmed();
        if (!m_groups[group].contains(key))
            m_groups[group].insert(key, line.mid(equals + 1).trimmed());
    }
    return true;
}

QString DesktopFile::value(const QString& group, const QString& key) const
{
    return unescape(m_groups.value(group).value(key));
}

QString DesktopFile::localValue(const QString& group, const QString& key) const
{
    const QHash<QString, QString> keys = m_groups.value(group);
    // nl_NL.UTF-8@euro: nl_NL@euro, nl_NL, nl@euro, nl, then the key itself
    const QString locale = QLocale::system().name();  // "nl_NL"
    const QString language = locale.section(QLatin1Char('_'), 0, 0);
    for (const QString& variant : {locale, language}) {
        const QString localKey = key + QLatin1Char('[') + variant + QLatin1Char(']');
        if (keys.contains(localKey))
            return unescape(keys.value(localKey));
    }
    return unescape(keys.value(key));
}

QStringList DesktopFile::list(const QString& group, const QString& key, QChar separator) const
{
    QStringList parts;
    QString part;
    const QString raw = m_groups.value(group).value(key);
    for (qsizetype index = 0; index < raw.size(); ++index) {
        const QChar c = raw[index];
        if (c == QLatin1Char('\\') && index + 1 < raw.size() && raw[index + 1] == separator) {
            part += separator;
            ++index;
        } else if (c == separator) {
            if (!part.trimmed().isEmpty())
                parts << unescape(part.trimmed());
            part.clear();
        } else {
            part += c;
        }
    }
    if (!part.trimmed().isEmpty())
        parts << unescape(part.trimmed());
    return parts;
}

QStringList splitExecLine(const QString& exec)
{
    // Words are separated by spaces; a word in double quotes may hold spaces, and in it \" \` \$ \\ stand for the
    // character itself
    QStringList words;
    QString word;
    bool inWord = false;
    bool quoted = false;
    for (qsizetype index = 0; index < exec.size(); ++index) {
        const QChar c = exec[index];
        if (quoted) {
            if (c == QLatin1Char('\\') && index + 1 < exec.size()) {
                word += exec[++index];
            } else if (c == QLatin1Char('"')) {
                quoted = false;
            } else {
                word += c;
            }
        } else if (c == QLatin1Char('"')) {
            quoted = true;
            inWord = true;
        } else if (c == QLatin1Char(' ') || c == QLatin1Char('\t')) {
            if (inWord)
                words << word;
            word.clear();
            inWord = false;
        } else {
            word += c;
            inWord = true;
        }
    }
    if (quoted)
        return {};
    if (inWord)
        words << word;
    return words;
}

QStringList expandExecLine(const QString& exec, const QString& filePath, const QString& name, const QString& icon,
                           const QString& desktopFile)
{
    QStringList result;
    const QString address = QUrl::fromLocalFile(filePath).toString(QUrl::FullyEncoded);
    for (const QString& word : splitExecLine(exec)) {
        // A field code alone as a word stands for whole words; inside a word it is replaced in place
        if (word == QStringLiteral("%i")) {
            if (!icon.isEmpty())
                result << QStringLiteral("--icon") << icon;
            continue;
        }
        if (word == QStringLiteral("%f") || word == QStringLiteral("%F")) {
            result << filePath;
            continue;
        }
        if (word == QStringLiteral("%u") || word == QStringLiteral("%U")) {
            result << address;
            continue;
        }
        QString expanded;
        bool dropped = false;
        for (qsizetype index = 0; index < word.size(); ++index) {
            if (word[index] != QLatin1Char('%') || index + 1 >= word.size()) {
                expanded += word[index];
                continue;
            }
            const QChar code = word[++index];
            switch (code.toLatin1()) {
            case '%': expanded += QLatin1Char('%'); break;
            case 'f': case 'F': expanded += filePath; break;
            case 'u': case 'U': expanded += address; break;
            case 'c': expanded += name; break;
            case 'k': expanded += desktopFile; break;
            case 'i': break;
            default: dropped = true; break;  // %d %D %n %N %v %m: deprecated, they go
            }
        }
        if (!expanded.isEmpty() || !dropped)
            result << expanded;
    }
    return result;
}

bool programExists(const QString& program)
{
    if (program.isEmpty())
        return false;
    if (program.contains(QLatin1Char('/')))
        return QFileInfo(program).isExecutable();
    return !QStandardPaths::findExecutable(program).isEmpty();
}

QStringList dataFolders()
{
    QStringList folders;
    QString home = qEnvironmentVariable("XDG_DATA_HOME");
    if (home.isEmpty())
        home = QDir::homePath() + QStringLiteral("/.local/share");
    folders << home;
    QString system = qEnvironmentVariable("XDG_DATA_DIRS");
    if (system.isEmpty())
        system = QStringLiteral("/usr/local/share:/usr/share");
    for (const QString& folder : system.split(QLatin1Char(':'), Qt::SkipEmptyParts))
        if (!folders.contains(folder))
            folders << folder;
    return folders;
}
