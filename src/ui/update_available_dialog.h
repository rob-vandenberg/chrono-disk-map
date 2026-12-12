#pragma once

#include "fixed_dialog.h"

// --- Version ------------------------------------------------------------
// update_available_dialog.h 1.0.33

// --- Version history ----------------------------------------------------
// v1.0.33: Copied from Chrono IP Scanner 1.5.132 for Chrono Disk Map
// v1.5.131: confirm; closeButton (changelist CO)
// v0.0.30: Close after the install closes only the box (the owner, Q31)
// v0.0.29: Initial release

class QDialogButtonBox;
class QLabel;
class QProgressBar;
class QPushButton;

namespace chrono_disk_map {

class Updater;

// The update's dialog box (REQUIREMENTS.md, Part A 11.4 to 11.6). It follows the update step by step: "Update
// available" (Download, Skip this update, Cancel; the download's progress and Stop), "Update downloaded" (Install,
// Close) and, once installed, Restart or Close. It closes by itself when there is nothing left to offer.
class UpdateAvailableDialog : public FixedDialog
{
    Q_OBJECT

public:
    explicit UpdateAvailableDialog(Updater& updater, QWidget* parent = nullptr);

    // Found by the automatic check: shown without taking the keyboard from someone who is typing.
    void showQuietly();

    QPushButton* downloadButton() const { return m_download; }
    QPushButton* skipButton() const { return m_skip; }
    QPushButton* stopButton() const { return m_stop; }
    QPushButton* installButton() const { return m_install; }
    QPushButton* restartButton() const { return m_restart; }
    QPushButton* closeButton() const { return m_close; }
    QLabel* problemLabel() const { return m_problem; }

public slots:
    // Close, Later, Esc or the close button: nothing while the file downloads or the system installs; after the
    // install only the box closes, and any later check brings it back with Restart.
    void reject() override;

private:
    void showState();
    void refit();
    // Download stopped, Installation cancelled: a box of its own with only Close.
    void confirm(const QString& title, const QString& text);

    Updater& m_updater;
    QLabel* m_message;
    QLabel* m_notes;
    QLabel* m_folder;
    QProgressBar* m_progress;
    QLabel* m_problem;
    QDialogButtonBox* m_buttons;
    QPushButton* m_skip;
    QPushButton* m_download;
    QPushButton* m_stop;
    QPushButton* m_install;
    QPushButton* m_restart;
    QPushButton* m_close;
};

} // namespace chrono_disk_map
