#pragma once

class QStyle;
class QStyleOption;
class QStyleOptionMenuItem;
class QWidget;

class QAction;

// --- Version ------------------------------------------------------------
// indented_menu_style.h 1.0.28

// --- Version history ----------------------------------------------------
// v1.0.28: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 9.3.4, 10.3)
// v1.2.98: No style of its own: the program's style (ScaledStyle) draws the steps, so the menu keeps its outlined
//          tick boxes and its scaling
// v1.2.97: A step per level: the View menu's Only ticks one or two steps in
// v1.2.96: Initial release: View > Show recognized and Show unrecognized one step in under Show listening

namespace chrono_disk_map {

// The View menu's Only ticks stand one or two steps in (the owner's mockup, 4 December 2026): the program's own style
// draws a marked item's tick box, text and highlight a tick box and its spacing further right per step.

// Marks the menu item to be drawn `level` steps in.
void indentMenuItem(QAction* action, int level);
// For a menu item marked by indentMenuItem: its option moved right by its steps into `moved`, and true.
bool indentedMenuItem(const QStyle& style, const QStyleOption* option, const QWidget* widget,
                      QStyleOptionMenuItem* moved);

} // namespace chrono_disk_map
