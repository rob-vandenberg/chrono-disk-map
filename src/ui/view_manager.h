#pragma once

#include "core/file_tree.h"

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// view_manager.h 2.0.54

// --- Version history ----------------------------------------------------
// v2.0.54: The About window is the shared CAboutBox
// v1.0.34: showAbout
// v1.0.33: setUpdater, offerUpdate: the update check
// v1.0.31: showSettings, setAppearance, showPreferences, eventFilter: the Settings window
// v0.2.21: A run with autoclose reports a path it cannot open without a box that waits for a click
// v0.2.20: Edit > Configure: the settings change, are stored and reach every view
// v0.2.19: Opening a snapshot
// v0.1.15: The new master scan and the scan of a view; the Windows menu's list of views
// v0.1.13: The views, for "Filtering..."
// v0.0.12: The scans' combined progress in the master status
// v0.0.9: The navigation actions
// v0.0.8: Initial release

struct AppSettings;
class CAboutBox;
class MainWindow;
class QMdiSubWindow;
class Scanner;
class QAction;
class ViewWindow;

// Opens the views in the main window's view area and keeps their master scans: a view on a place that a master scan
// already covers uses that scan (SPECIFICATION.md 3.3); a master scan lives as long as a view shows it (12.4).
class QSettings;
namespace chrono_disk_map {
class Appearance;
class SettingsWindow;
class UpdateAvailableDialog;
class Updater;
}

class ViewManager : public QObject
{
    Q_OBJECT

public:
    ViewManager(MainWindow* window, AppSettings& settings);
    // Takes changed settings: stores them and applies them to every view and scan
    void applySettings(const AppSettings& settings);
    // Shows settings in every view and scan without storing them (the Settings window, while it is open)
    void showSettings(const AppSettings& settings);
    // The theme and scale, and the settings file they live in, for the Settings window (main() gives them)
    void setAppearance(QSettings* store, chrono_disk_map::Appearance* appearance);
    // Edit > Preferences...: the Settings window, one at a time, in front
    void showPreferences();
    // The update check (main() gives it): Check Now, the About window's Check for Update, the offer and the Restart
    void setUpdater(chrono_disk_map::Updater* updater);
    // Help > About and F1: the About window, one at a time, in front (application-requirements.md 16)
    void showAbout();
    ~ViewManager() override;

    // Opens a view on a folder; returns nullptr (after telling the user why) when it cannot be scanned
    ViewWindow* openView(const QString& path);
    // Opens a view on a snapshot (13.2); returns nullptr (after telling the user why) when it cannot be read
    ViewWindow* openSnapshot(const QString& file);
    // A run that closes itself (autoclose): a path that cannot be opened is reported in the log console and on the
    // terminal, never in a message box that waits for a click
    void setUnattended(bool unattended) { m_unattended = unattended; }
    ViewWindow* activeView() const;
    std::size_t masterScanCount() const { return m_scans.size(); }

protected:
    // Closing the main window while Settings is open: Settings closes first, with its "Unsaved changes" question;
    // its Cancel keeps both open
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void warn(const QString& text);
    bool m_unattended = false;
    struct MasterScan
    {
        std::unique_ptr<Scanner> scanner;
        int views = 0;
    };

    NodeIndex findFocus(const Scanner& scanner, const QByteArray& path) const;
    ViewWindow* addView(Scanner* scanner, NodeIndex focus);
    void viewClosed(Scanner* scanner);
    void newMasterScan();
    void scanActiveView();
    void listViewsInMenu();
    void updateMasterStatus();
    void updateActions();

    MainWindow* m_window;
    AppSettings& m_settings;
    QSettings* m_store = nullptr;
    chrono_disk_map::Appearance* m_appearance = nullptr;
    // Without main()'s, as in a test: the window's own, made when Preferences first opens
    std::unique_ptr<QSettings> m_ownStore;
    std::unique_ptr<chrono_disk_map::Appearance> m_ownAppearance;
    QPointer<chrono_disk_map::SettingsWindow> m_preferences;
    chrono_disk_map::Updater* m_updater = nullptr;
    std::unique_ptr<chrono_disk_map::Updater> m_ownUpdater;  // without main()'s, as in a test
    QPointer<CAboutBox> m_about;
    QPointer<chrono_disk_map::UpdateAvailableDialog> m_updateDialog;
    bool m_updateWaiting = false;  // an automatic check found an update that waits for the main window
    // An update found: in front when asked for by hand, else once the main window is on screen (11.4 item 4)
    void offerUpdate(bool byHand);
    void offerWaitingUpdate();
    std::vector<MasterScan> m_scans;
    QList<QPointer<ViewWindow>> m_views;  // every open view; a closed one turns null
    QTimer m_statusTimer;  // updates the master status while a scan runs
    QList<QAction*> m_viewListActions;  // the views at the end of the Windows menu
};
