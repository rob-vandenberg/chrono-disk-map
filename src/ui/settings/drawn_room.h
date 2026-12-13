#pragma once

#include <QMargins>

#include <optional>

class QWidget;

// --- Version ------------------------------------------------------------
// drawn_room.h 1.0.38

// --- Version history ----------------------------------------------------
// v1.0.38: Initial release: the empty room inside a widget's box around what it draws

namespace chrono_disk_map {

// The empty rows and columns inside the widget's box around what the widget draws itself (its text, its outline),
// at its present size; nothing when it draws nothing. Never called while a layout is busy: Qt lays out the window
// before it draws a widget (application-requirements.md, section 4 item 3: gaps run from what is drawn).
std::optional<QMargins> drawnRoomInside(QWidget* widget);

} // namespace chrono_disk_map
