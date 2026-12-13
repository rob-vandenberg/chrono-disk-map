#include "keyboard_shortcuts.h"

#include <QAction>
#include <QSettings>
#include <QStringList>

// --- Version ------------------------------------------------------------
// keyboard_shortcuts.cpp 1.0.43

// --- Version history ----------------------------------------------------
// v1.0.43: Initial release: every action of the main window with its keys, kept between runs
//          (application-requirements.md section 19)

namespace chrono_disk_map {

namespace {

const QString group = QStringLiteral("keyboard-shortcuts/");

QStringList asText(const QList<QKeySequence>& keys)
{
    QStringList texts;
    for (const QKeySequence& key : keys)
        texts.append(key.toString(QKeySequence::PortableText));
    return texts;
}

} // namespace

KeyboardShortcuts::KeyboardShortcuts(QObject* parent)
    : QObject(parent)
{
}

void KeyboardShortcuts::add(const QString& id, QAction* action)
{
    m_entries.append({id, action, action->shortcuts()});
}

void KeyboardShortcuts::load()
{
    const QSettings settings;
    for (const Entry& entry : std::as_const(m_entries)) {
        if (!settings.contains(group + entry.id)) {
            entry.action->setShortcuts(entry.standard);
            continue;
        }
        QList<QKeySequence> keys;
        for (const QString& text : settings.value(group + entry.id).toStringList()) {
            const QKeySequence key = QKeySequence::fromString(text, QKeySequence::PortableText);
            if (!key.isEmpty())
                keys.append(key);
        }
        entry.action->setShortcuts(keys);
    }
}

void KeyboardShortcuts::show(const QHash<QString, QList<QKeySequence>>& keys)
{
    for (const Entry& entry : std::as_const(m_entries))
        if (keys.contains(entry.id))
            entry.action->setShortcuts(keys.value(entry.id));
}

void KeyboardShortcuts::save(const QHash<QString, QList<QKeySequence>>& keys)
{
    QSettings settings;
    for (const Entry& entry : std::as_const(m_entries)) {
        if (!keys.contains(entry.id))
            continue;
        const QList<QKeySequence>& given = keys.value(entry.id);
        entry.action->setShortcuts(given);
        // Standard keys are not written down, so that a later version's new standard reaches the person
        if (given == entry.standard)
            settings.remove(group + entry.id);
        else
            settings.setValue(group + entry.id, asText(given));
    }
}

QList<QKeySequence> KeyboardShortcuts::keysOf(const QString& id) const
{
    for (const Entry& entry : m_entries)
        if (entry.id == id)
            return entry.action->shortcuts();
    return {};
}

QList<QKeySequence> KeyboardShortcuts::standardOf(const QString& id) const
{
    for (const Entry& entry : m_entries)
        if (entry.id == id)
            return entry.standard;
    return {};
}

QString KeyboardShortcuts::nameOf(const QString& id) const
{
    for (const Entry& entry : m_entries)
        if (entry.id == id)
            return entry.action->text().remove(QLatin1Char('&'));
    return {};
}

bool KeyboardShortcuts::isReserved(const QKeySequence& key)
{
    return key == QKeySequence(Qt::Key_Tab) || key == QKeySequence(Qt::SHIFT | Qt::Key_Tab)
        || key == QKeySequence(Qt::SHIFT | Qt::Key_Backtab) || key == QKeySequence(Qt::Key_Backtab);
}

} // namespace chrono_disk_map
