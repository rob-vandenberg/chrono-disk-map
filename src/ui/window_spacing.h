#pragma once

// --- Version ------------------------------------------------------------
// window_spacing.h 1.0.30

// --- Version history ----------------------------------------------------
// v1.0.30: Copied whole from Chrono IP Scanner 1.5.131 (APPLICATION-REQUIREMENTS.md 2.5, application-requirements.md 10.4)
// v1.1.66: Initial release: the spacing standard for every window but the main one

class QBoxLayout;

namespace chrono_disk_map {

// The spacing standard (APPLICATION-REQUIREMENTS.md, section 2.5), scaled: 12 pixels between the window's edge and
// its content on all four sides, and 24 above the row of buttons, which is the layout's last item. Six between two
// buttons comes from the program's style.
void applySpacingStandard(QBoxLayout* windowLayout);

// The same for every message box of Qt (QMessageBox), from the moment it shows.
void spaceMessageBoxes();

} // namespace chrono_disk_map
