#pragma once

#include <QDialog>

// --- Version ------------------------------------------------------------
// fixed_dialog.h 1.0.31

// --- Version history ----------------------------------------------------
// v1.0.31: Copied whole from Chrono IP Scanner 1.5.131
// v0.0.22: The centring shared with the windows
// v0.0.9: Initial release

namespace chrono_disk_map {

// Centres a window or dialog box on the main window (the window of its parent), or on the desktop when that is not
// visible (REQUIREMENTS.md, Part A sections 3 and 4).
void centreOnMainWindow(QWidget* shown);

// A dialog box (REQUIREMENTS.md, Part A section 4): a fixed size that follows the UI scaling up and down, only a
// close button, and centred on the main window, or on the desktop when that is not visible.
class FixedDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FixedDialog(QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;

private:
    void fitAndCentre();
};

} // namespace chrono_disk_map
