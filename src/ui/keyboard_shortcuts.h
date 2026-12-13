#pragma once

#include <QKeySequence>
#include <QList>
#include <QObject>
#include <QString>

// --- Version ------------------------------------------------------------
// keyboard_shortcuts.h 1.0.43

// --- Version history ----------------------------------------------------
// v1.0.43: Initial release: every action of the main window with its keys, kept between runs
//          (application-requirements.md section 19)

class QAction;

namespace chrono_disk_map {

// Every action of the program that can have a key, with its standard keys and the keys the person gave it
// (application-requirements.md 19.1). The keys are kept in the settings under keyboard-shortcuts/<id>; an action
// without an entry there has its standard keys. The menu shows an action's first key (19.2 item 6).
class KeyboardShortcuts : public QObject
{
public:
    struct Entry
    {
        QString id;
        QAction* action = nullptr;
        QList<QKeySequence> standard;
    };

    explicit KeyboardShortcuts(QObject* parent = nullptr);

    // Adds an action in the order the list shows it, with the keys it has now as its standard keys
    void add(const QString& id, QAction* action);
    // Gives every action the keys kept in the settings
    void load();
    // Gives the actions these keys (by id), at once, without keeping them; an action missing from `keys` keeps what
    // it has
    void show(const QHash<QString, QList<QKeySequence>>& keys);
    // Gives the actions these keys (by id) and keeps them; an action missing from `keys` keeps what it has
    void save(const QHash<QString, QList<QKeySequence>>& keys);

    const QList<Entry>& entries() const { return m_entries; }
    // The keys an action has now, and its standard keys
    QList<QKeySequence> keysOf(const QString& id) const;
    QList<QKeySequence> standardOf(const QString& id) const;
    // The name an action has in the menu, without its mnemonic
    QString nameOf(const QString& id) const;
    // A key the program keeps for itself (19.6): Tab and Shift+Tab move between the fields
    static bool isReserved(const QKeySequence& key);

private:
    QList<Entry> m_entries;
};

} // namespace chrono_disk_map
