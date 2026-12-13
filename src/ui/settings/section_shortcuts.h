#pragma once

#include "settings/settings_section.h"

#include <QHash>
#include <QKeySequence>
#include <QList>

// --- Version ------------------------------------------------------------
// section_shortcuts.h 1.0.43

// --- Version history ----------------------------------------------------
// v1.0.43: Initial release (application-requirements.md section 19)

class QGridLayout;
class QWidget;

namespace chrono_disk_map {

class KeyboardShortcuts;

// Keyboard shortcuts (application-requirements.md section 19): every action with its keys, one list that scrolls.
// × removes a key at once, + asks for a new one; OK keeps the keys, Cancel takes them back.
class ShortcutsSection : public SettingsSection
{
    Q_OBJECT

public:
    explicit ShortcutsSection(const SettingsContext& context);

    void load() override;
    void apply() override;
    void showDefaults() override;
    bool hasChanges() const override;
    // Every change works at once, while the window is open; Cancel puts back the keys as they were
    // (application-requirements.md 5.2)
    void store() override;
    void revert() override;

    // The keys as the list shows them now, by action, for the tests
    QList<QKeySequence> shownKeys(const QString& id) const { return m_keys.value(id); }
    // What + does for this action with this key, without its dialog box, for the tests
    void giveKey(const QString& id, const QKeySequence& key);

private:
    void fillList();
    void addKey(const QString& id);
    void removeKey(const QString& id, const QKeySequence& key);

    KeyboardShortcuts* m_shortcuts;
    QWidget* m_list;
    QGridLayout* m_grid;
    QHash<QString, QList<QKeySequence>> m_keys;
    QHash<QString, QList<QKeySequence>> m_loaded;
};

SettingsSection* createShortcutsSection(const SettingsContext& context);

} // namespace chrono_disk_map
