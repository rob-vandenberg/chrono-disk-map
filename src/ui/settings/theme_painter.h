#pragma once

#include <QStyle>

class QPainter;
class QStyleOption;
class QStyleOptionComplex;
class QWidget;

// --- Version ------------------------------------------------------------
// theme_painter.h 1.0.28

// --- Version history ----------------------------------------------------
// v1.0.28: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 9.3.4, 10.3)
// v1.5.131: Initial release: the parts Fusion would shade itself, drawn from the named colours (changelist CO)

namespace chrono_disk_map {

// The parts Fusion would otherwise shade by itself from the palette, drawn by the program from the theme's named
// colours (application-requirements.md, section 9.3 item 3): button fill and outline, field outlines, frames, column
// headers, scroll bars, the slider groove, tick boxes and round buttons, and menu separators. Each is drawn at its
// real size, its one-pixel lines through the middle of whole pixels, also when the painter is enlarged or reduced
// (section 10.8, trap 14). Each returns false for a part it does not draw.
bool paintThemedPrimitive(QStyle::PrimitiveElement element, const QStyleOption* option, QPainter* painter,
                          const QWidget* widget);
bool paintThemedControl(QStyle::ControlElement element, const QStyleOption* option, QPainter* painter,
                        const QWidget* widget);
// The scroll bar as a whole; the slider's groove only (the rest of the slider is Fusion's, drawn after it).
bool paintThemedComplex(const QStyle* style, QStyle::ComplexControl control, const QStyleOptionComplex* option,
                        QPainter* painter, const QWidget* widget);

} // namespace chrono_disk_map
