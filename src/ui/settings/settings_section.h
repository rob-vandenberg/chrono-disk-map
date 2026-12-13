#pragma once

#include <QHash>
#include <QVariant>
#include <QWidget>

#include <functional>

// --- Version ------------------------------------------------------------
// settings_section.h 1.0.43

// --- Version history ----------------------------------------------------
// v1.0.43: SettingsContext::shortcuts
// v1.0.38: measureDrawing: the page's gaps measured from what is drawn, at once
// v1.0.33: The Updater for General > Check Now; the factory reset of General
// v1.0.31: Adapted from Chrono IP Scanner 1.5.131: the sections of Chrono Disk Map, its map settings shown at once
// v1.5.131: addHeading starts a framed group, addSeparator ends it (changelist CO)
// v1.2.96: changed() and watchFields(), so Apply follows every change
// v1.0.51: hasChanges, for Esc
// v1.0.35: finishEditing and keepsOnCancel, for an edit not saved yet
// v0.0.3: Initial release, adapted from Chrono Rename

class QLabel;
class QSettings;
class QVBoxLayout;
struct AppSettings;

namespace chrono_disk_map {

class Appearance;
class KeyboardShortcuts;
class Updater;

// What the sections of the settings window work on.
struct SettingsContext
{
    QSettings& settings;
    Appearance& appearance;
    // The map's settings as the window shows them now: every change is in it at once and shown by showMap
    AppSettings& map;
    // The map's settings as they were saved last, for Cancel and for what has changed
    const AppSettings& savedMap;
    // Shows `map` in every open view, without saving it
    std::function<void()> showMap;
    // Check Now on General asks it; none in tests that need no check
    Updater* updater = nullptr;
    // The actions and their keys, for Keyboard shortcuts; none in tests that need no keys
    KeyboardShortcuts* shortcuts = nullptr;
};

// The content of one section of the settings window. Its constructor builds
// the fields; nothing is kept before apply().
class SettingsSection : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsSection(QWidget* parent = nullptr);

    // Shows the settings as they are.
    virtual void load() = 0;
    // OK was pressed.
    virtual void apply() = 0;
    // Shows the standard settings; apply() keeps them.
    virtual void showDefaults() = 0;
    // Puts what the fields show into the map's settings, which the window then shows at once (application-requirements.md
    // 5.2); a section without map settings has nothing to put.
    virtual void store() {}
    // Cancel: takes back what was already shown outside the window.
    virtual void revert() {}
    // OK, Cancel or closing while something is edited and not saved yet (Settings > Services): the section asks
    // what to do with it. False: the person chose to stay in the window.
    virtual bool finishEditing() { return true; }
    // After finishEditing saved the edit on Cancel or closing, the window keeps every change, as OK does.
    virtual bool keepsOnCancel() const { return false; }
    // Whether the person changed something since load(): every field compared with how it was then. A section
    // whose fields are no settings says it itself.
    virtual bool hasChanges() const;
    // The fields as load() left them, for hasChanges().
    void rememberFields();
    // What the page draws measured now, once it is laid out, so that its height is known before it is shown
    void measureDrawing();
    // Emits changed() whenever one of the section's fields changes.
    void watchFields();

signals:
    // Something shown in the section changed; hasChanges() says whether it differs from what is saved.
    void changed();

protected:
    // The rows stand under each other in it, with the room below them: inside the frame of the group addHeading
    // started, until addSeparator ends that group.
    QVBoxLayout* rows() const { return m_rows; }
    // Starts a group: its heading, and a frame that holds the rows added after it.
    QLabel* addHeading(const QString& text);
    // Ends the group of the last heading; without one, a line between the rows.
    void addSeparator();
    // The rows take all of the height; one of them must be able to grow.
    void fillHeight();
    // Indented under the row before it.
    void addIndented(QWidget* widget);

private:
    QHash<const QWidget*, QVariant> fieldValues() const;

    QVBoxLayout* m_page;  // the groups, under each other
    QVBoxLayout* m_rows;  // where the rows go now: the frame of the last group, or the page
    int m_groups = 0;
    QHash<const QWidget*, QVariant> m_loaded;
};

} // namespace chrono_disk_map
