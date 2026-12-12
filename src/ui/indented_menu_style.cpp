#include "indented_menu_style.h"

#include <QAction>
#include <QMenu>
#include <QStyle>
#include <QStyleOptionMenuItem>

// --- Version ------------------------------------------------------------
// indented_menu_style.cpp 1.0.28

// --- Version history ----------------------------------------------------
// v1.0.28: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 9.3.4, 10.3)
// v1.2.98: No style of its own: indentedMenuItem() for the program's style
// v1.2.97: A step per level: the View menu's Only ticks one or two steps in
// v1.2.96: Initial release: View > Show recognized and Show unrecognized one step in under Show listening

namespace chrono_disk_map {

namespace {

constexpr const char* indentedProperty = "chrono-indented";

} // namespace

bool indentedMenuItem(const QStyle& style, const QStyleOption* option, const QWidget* widget,
                      QStyleOptionMenuItem* moved)
{
    const auto* menu = qobject_cast<const QMenu*>(widget);
    const auto* item = qstyleoption_cast<const QStyleOptionMenuItem*>(option);
    if (menu == nullptr || item == nullptr) {
        return false;
    }
    const QAction* action = menu->actionAt(item->rect.center());
    const int level = action != nullptr ? action->property(indentedProperty).toInt() : 0;
    if (level <= 0) {
        return false;
    }
    const int step = style.pixelMetric(QStyle::PM_IndicatorWidth, nullptr, widget)
                     + style.pixelMetric(QStyle::PM_CheckBoxLabelSpacing, nullptr, widget);
    *moved = *item;
    moved->rect.setLeft(moved->rect.left() + level * step);
    return true;
}

void indentMenuItem(QAction* action, int level)
{
    action->setProperty(indentedProperty, level);
}

} // namespace chrono_disk_map
