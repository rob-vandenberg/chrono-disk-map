#pragma once

#include "settings/settings_section.h"
#include "ui/app_settings.h"

#include <QDialog>

class QCloseEvent;
class QKeyEvent;
class QShowEvent;

// --- Version ------------------------------------------------------------
// settings_window.h 1.0.46

// --- Version history ----------------------------------------------------
// v1.0.46: changesSection: Page Up and Page Down change the section
// v1.0.43: The keyboard shortcuts in the sections' context
// v1.0.38: The smallest height measured from General at the scale in use
// v1.0.36: The title bar no longer counted in the first and smallest size
// v1.0.33: The Updater for General > Check Now; the factory reset of General
// v1.0.31: Adapted from Chrono IP Scanner 1.5.131: the sections of Chrono Disk Map, its map settings shown at once
// v1.5.131: cancel() and closeEvent: the Unsaved changes warning (changelist CO)
// v1.2.96: showApply: Apply greyed while no change is pending
// v1.2.87: Apply: what OK does, without closing
// v1.1.70: No message label
// v1.1.66: First size and smallest size with the title bar included
// v1.0.51: keyPressEvent: Enter never presses OK, Esc asks first when something was changed
// v0.0.3: Initial release, adapted from Chrono Rename

class QListWidget;
class QPushButton;
class QScrollArea;
class QStackedWidget;

namespace chrono_disk_map {

// Edit > Preferences...: "Chrono Disk Map - Settings", the sections as a list on the left, the fields of the chosen
// one on the right (application-requirements.md 1 to 7). Every change is shown at once; OK and Apply save it, Cancel
// puts back what was saved last.
class SettingsWindow : public QDialog
{
    Q_OBJECT

public:
    // `map` is the map's settings in use; mapShown gives every change of them at once, mapSaved what OK or Apply saved.
    SettingsWindow(QSettings& settings, Appearance& appearance, const AppSettings& map, Updater* updater = nullptr,
                   QWidget* parent = nullptr, KeyboardShortcuts* shortcuts = nullptr);

    void showSection(const QString& id);
    QString currentSection() const;
    SettingsSection* section(const QString& id) const;
    // Of the section shown.
    void restoreDefaults();

    void accept() override;
    // Undoes every change and closes, without asking.
    void reject() override;
    // Cancel, Esc and the close button: asks first when something is not saved, then saves or discards.
    void cancel();
    // What OK does, without closing: false when the person chose to stay with an edit not saved yet.
    bool apply();

signals:
    // Apply saved the settings: what shows them puts them in use, as after OK.
    void applied();
    // The map's settings as the window shows them now, not saved: every open view shows them at once.
    void mapShown(const AppSettings& map);
    // OK or Apply saved the map's settings.
    void mapSaved(const AppSettings& map);
    // General > Delete All Settings was confirmed: every settings file goes and the program starts again (12)
    void factoryResetRequested();

protected:
    void done(int result) override;
    void changeEvent(QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    // Enter never presses OK; Esc asks first when something was changed (the owner, 2 December 2026).
    void keyPressEvent(QKeyEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    // General laid out anew (what its page draws was measured): the smallest height follows it
    bool eventFilter(QObject* watched, QEvent* event) override;
    // Page Up or Page Down in this window, outside a number field: the section above or below. True: the key is used
    bool changesSection(QObject* receiver, const QKeyEvent* key);

private:
    void fitSidebar();
    // Apply is enabled while a section has a change that is not saved yet.
    void showApply();
    // A section changed: its fields go into the map's settings, which every view shows at once.
    void sectionChanged(SettingsSection* section);
    void fitToScale();
    void resizeToScale();
    void keepSmallest();
    QSize withinScreen(const QSize& size) const;

    AppSettings m_map;       // as the window shows it now
    AppSettings m_savedMap;  // as it was saved last
    const SettingsContext m_context;
    QListWidget* m_sidebar;
    QStackedWidget* m_pages;
    QStringList m_ids;
    QList<SettingsSection*> m_sections;
    SettingsSection* m_general = nullptr;
    QPushButton* m_apply = nullptr;
    QSizeF m_sizeAtFullScale; // the person's own, as it is at 100%
    QSize m_givenSize;        // the one given for a scale, which is not the person's
    bool m_fitting = false;
    bool m_sizeChosen = false; // the person made the window another size (kept between runs)
};

} // namespace chrono_disk_map
