#include "settings/theme_painter.h"

#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "settings/theme.h"

#include <QAbstractItemView>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QSlider>
#include <QTransform>
#include <QStyleOption>
#include <QWidget>
#include <QtMath>

// --- Version ------------------------------------------------------------
// theme_painter.cpp 2.0.54

// --- Version history ----------------------------------------------------
// v2.0.54: Scroll bars of section 2.6: no arrows, no border, the groove with 4 px rounded end corners, the handle a
//          pill 2 px in from both sides
// v2.0.48: RealPixels takes the control's own pixels: above 100% every outline lay one pixel outside the control
//          and its rounded corners were cut off to a light dot (the owner); differs from Chrono IP Scanner's copy
// v1.0.41: Copied whole from Chrono IP Scanner (scaled_style 1.5.134): the whole slider in the named colours
//          slider_fill, slider_handle and slider_tick; a slider as tall as its handle reaches (10.3, 9.3)
// v1.0.28: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 9.3.4, 10.3)
// v1.5.131: Initial release: the parts Fusion would shade itself, drawn from the named colours (changelist CO)

namespace chrono_disk_map {

namespace {

constexpr int buttonRounding = 3;
constexpr int fieldRounding = 3;
constexpr int indicatorRounding = 2;
constexpr int scrollBarCorner = 4;      // the end corners of a scroll bar (application-requirements.md 2.6)
constexpr int scrollBarHandleSide = 2;  // between a scroll bar's handle and its sides

QColor colour(ThemeColour name)
{
    return themeColour(name);
}

bool enabled(const QStyleOption& option)
{
    return (option.state & QStyle::State_Enabled) != 0;
}

bool hasFocusOrHover(const QStyleOption& option)
{
    return enabled(option) && (option.state & (QStyle::State_HasFocus | QStyle::State_MouseOver)) != 0;
}

// The device pixels of a rectangle drawn through this mapping: where the middles of its first and last pixel land.
// The copier of ScaledStyle lays the middle of the first and the last pixel of a control drawn at 100% onto the
// middle of the real ones; rounded outwards instead, the edges fell a pixel outside the control above 100%.
QRect devicePixels(const QTransform& mapping, const QRect& rect)
{
    const QPointF first = mapping.map(QPointF(rect.left() + 0.5, rect.top() + 0.5));
    const QPointF last = mapping.map(QPointF(rect.right() + 0.5, rect.bottom() + 0.5));
    return QRect(QPoint(qFloor(first.x()), qFloor(first.y())), QPoint(qFloor(last.x()), qFloor(last.y())));
}

// Draws in device pixels: a painter enlarged or reduced (the copier of ScaledStyle) is undone for the drawing, so a
// one-pixel line stays one whole pixel. The rectangle given is in the painter's own coordinates.
class RealPixels
{
public:
    RealPixels(QPainter& painter, const QRect& rect)
        : m_painter(painter)
        , m_rect(devicePixels(painter.transform(), rect))
        , m_mapping(painter.transform())
    {
        m_painter.save();
        m_painter.resetTransform();
        m_painter.setRenderHint(QPainter::Antialiasing);
    }
    ~RealPixels() { m_painter.restore(); }
    RealPixels(const RealPixels&) = delete;
    RealPixels& operator=(const RealPixels&) = delete;

    [[nodiscard]] QRect rect() const { return m_rect; }
    // Another rectangle in the same painter coordinates as the one given, in device pixels.
    [[nodiscard]] QRect map(const QRect& rect) const { return devicePixels(m_mapping, rect); }
    // The rectangle moved in by half a pixel on each side: a 1 pixel pen on it covers whole pixels.
    [[nodiscard]] QRectF outline() const { return QRectF(m_rect).adjusted(0.5, 0.5, -0.5, -0.5); }

private:
    QPainter& m_painter;
    QRect m_rect;
    QTransform m_mapping;
};

void fillAndOutline(QPainter& painter, const QRectF& outline, qreal rounding, const QBrush& fill, const QColor& line)
{
    painter.setPen(QPen(line, 1));
    painter.setBrush(fill);
    painter.drawRoundedRect(outline, rounding, rounding);
}

void paintButton(const QStyleOption& option, QPainter& painter)
{
    const RealPixels real(painter, option.rect);
    const QRectF outline = real.outline();
    QBrush fill;
    if ((option.state & (QStyle::State_Sunken | QStyle::State_On)) != 0) {
        fill = colour(ThemeColour::ButtonPressed);
    } else {
        QLinearGradient gradient(outline.topLeft(), outline.bottomLeft());
        gradient.setColorAt(0, colour(ThemeColour::ButtonTop));
        gradient.setColorAt(1, colour(ThemeColour::ButtonBottom));
        fill = gradient;
    }
    const QColor line = hasFocusOrHover(option) ? colour(ThemeColour::Focus) : colour(ThemeColour::ButtonBorder);
    fillAndOutline(painter, outline, scaledSize(buttonRounding), fill, line);
}

void paintField(const QStyleOption& option, QPainter& painter, bool withFill)
{
    const RealPixels real(painter, option.rect);
    const QColor line = (option.state & QStyle::State_HasFocus) != 0 && enabled(option) ? colour(ThemeColour::Focus)
                                                                                         : colour(ThemeColour::FieldBorder);
    fillAndOutline(painter, real.outline(), scaledSize(fieldRounding),
                   withFill ? QBrush(option.palette.base()) : QBrush(Qt::NoBrush), line);
}

void paintFrame(const QStyleOption& option, QPainter& painter, ThemeColour name)
{
    const RealPixels real(painter, option.rect);
    painter.setPen(QPen(colour(name), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(real.outline());
}

void paintIndicator(QStyle::PrimitiveElement element, const QStyleOption& option, QPainter& painter)
{
    const RealPixels real(painter, option.rect);
    const QRectF outline = real.outline();
    const bool round = element == QStyle::PE_IndicatorRadioButton;
    painter.setPen(QPen(colour(ThemeColour::IndicatorBorder), 1));
    painter.setBrush(colour(ThemeColour::IndicatorFill));
    if (round) {
        painter.drawEllipse(outline);
    } else {
        painter.drawRoundedRect(outline, scaledSize(indicatorRounding), scaledSize(indicatorRounding));
    }
    const QColor mark = enabled(option) ? colour(ThemeColour::IndicatorMark) : colour(ThemeColour::DisabledText);
    const QRectF inside = QRectF(real.rect());
    if (round) {
        if ((option.state & QStyle::State_On) != 0) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(mark);
            const qreal dot = inside.width() * 0.5;
            painter.drawEllipse(QRectF(0, 0, dot, dot).translated(inside.center() - QPointF(dot / 2, dot / 2)));
        }
        return;
    }
    if ((option.state & QStyle::State_NoChange) != 0) {
        painter.setPen(QPen(mark, qMax(1.0, inside.height() / 8.0), Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(inside.left() + inside.width() * 0.28, inside.center().y()),
                         QPointF(inside.right() - inside.width() * 0.28, inside.center().y()));
    } else if ((option.state & QStyle::State_On) != 0) {
        QPainterPath tick;
        tick.moveTo(inside.left() + inside.width() * 0.24, inside.top() + inside.height() * 0.52);
        tick.lineTo(inside.left() + inside.width() * 0.43, inside.top() + inside.height() * 0.72);
        tick.lineTo(inside.left() + inside.width() * 0.77, inside.top() + inside.height() * 0.30);
        painter.setPen(QPen(mark, qMax(1.0, inside.height() / 7.0), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(tick);
    }
}

void paintHeaderSection(const QStyleOption& option, QPainter& painter)
{
    const RealPixels real(painter, option.rect);
    const QRectF area(real.rect());
    QLinearGradient gradient(area.topLeft(), area.bottomLeft());
    gradient.setColorAt(0, colour(ThemeColour::HeaderTop));
    gradient.setColorAt(1, colour(ThemeColour::HeaderBottom));
    painter.setPen(Qt::NoPen);
    painter.setBrush(gradient);
    painter.drawRect(area);
    // The line under every header and the line between two of them, through the middle of whole pixels.
    painter.setPen(QPen(colour(ThemeColour::HeaderBorder), 1));
    const qreal bottom = area.bottom() - 0.5;
    const qreal right = area.right() - 0.5;
    painter.drawLine(QPointF(area.left(), bottom), QPointF(area.right(), bottom));
    painter.drawLine(QPointF(right, area.top()), QPointF(right, area.bottom()));
}

void paintMenuSeparator(const QStyleOption& option, QPainter& painter)
{
    const RealPixels real(painter, option.rect);
    const QRectF area(real.rect());
    const qreal middle = qFloor(area.center().y()) + 0.5;
    painter.setPen(QPen(colour(ThemeColour::Separator), 1));
    painter.drawLine(QPointF(area.left() + scaledSize(6), middle), QPointF(area.right() - scaledSize(6), middle));
}

void paintArrow(QPainter& painter, const QRectF& area, Qt::ArrowType direction, const QColor& colour)
{
    const qreal size = qMin(area.width(), area.height()) * 0.3;
    const QPointF centre = area.center();
    QPolygonF arrow;
    switch (direction) {
    case Qt::UpArrow:
        arrow << centre + QPointF(-size, size / 2) << centre + QPointF(size, size / 2) << centre + QPointF(0, -size / 2);
        break;
    case Qt::DownArrow:
        arrow << centre + QPointF(-size, -size / 2) << centre + QPointF(size, -size / 2) << centre + QPointF(0, size / 2);
        break;
    case Qt::LeftArrow:
        arrow << centre + QPointF(size / 2, -size) << centre + QPointF(size / 2, size) << centre + QPointF(-size / 2, 0);
        break;
    default:
        arrow << centre + QPointF(-size / 2, -size) << centre + QPointF(-size / 2, size) << centre + QPointF(size / 2, 0);
        break;
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(colour);
    painter.drawPolygon(arrow);
}

void paintScrollBar(const QStyle& style, const QStyleOptionSlider& bar, QPainter& painter, const QWidget* widget)
{
    // application-requirements.md 2.6: no border and no arrows; the groove over the whole bar with rounded end
    // corners; the handle a pill, a margin in from both sides and reaching the ends of its place.
    const QRect handle = style.subControlRect(QStyle::CC_ScrollBar, &bar, QStyle::SC_ScrollBarSlider, widget);
    const bool horizontal = bar.orientation == Qt::Horizontal;
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    const qreal corner = scaledSize(scrollBarCorner);
    QPainterPath groove;
    groove.addRoundedRect(QRectF(bar.rect), corner, corner);
    painter.fillPath(groove, colour(ThemeColour::ScrollbarGroove));
    if (!handle.isEmpty() && bar.maximum > bar.minimum) {
        const int side = scaledSize(scrollBarHandleSide);
        const QRectF shown =
            horizontal ? QRectF(handle).adjusted(0, side, 0, -side) : QRectF(handle).adjusted(side, 0, -side, 0);
        const bool active = (bar.activeSubControls & QStyle::SC_ScrollBarSlider) != 0
                            && (bar.state & (QStyle::State_MouseOver | QStyle::State_Sunken)) != 0;
        const qreal rounding = (horizontal ? shown.height() : shown.width()) / 2;
        QPainterPath pill;
        pill.addRoundedRect(shown, rounding, rounding);
        painter.fillPath(pill,
                         active ? colour(ThemeColour::ScrollbarHandleHover) : colour(ThemeColour::ScrollbarHandle));
    }
    painter.restore();
}

void paintSlider(const QStyle& style, const QStyleOptionSlider& slider, QPainter& painter, const QWidget* widget)
{
    // The groove, its filled part up to the handle, the tick marks and the handle (application-requirements.md,
    // section 9.3 item 3, and the palette's slider_groove, slider_fill, slider_handle and slider_tick).
    const QRect groove = style.subControlRect(QStyle::CC_Slider, &slider, QStyle::SC_SliderGroove, widget);
    const QRect handle = style.subControlRect(QStyle::CC_Slider, &slider, QStyle::SC_SliderHandle, widget);
    const bool horizontal = slider.orientation == Qt::Horizontal;
    const qreal thickness = scaledSize(4);
    {
        const RealPixels real(painter, groove);
        const QRectF area(real.rect());
        const QRectF track = horizontal ? QRectF(area.left(), area.center().y() - thickness / 2, area.width(), thickness)
                                        : QRectF(area.center().x() - thickness / 2, area.top(), thickness, area.height());
        painter.setPen(Qt::NoPen);
        painter.setBrush(colour(ThemeColour::SliderGroove));
        painter.drawRoundedRect(track, thickness / 2, thickness / 2);
        // The filled part, from the start of the groove to the middle of the handle.
        const QRectF realHandle = QRectF(real.map(handle));
        QRectF filled = track;
        if (horizontal) {
            (slider.upsideDown ? filled.setLeft(realHandle.center().x()) : filled.setRight(realHandle.center().x()));
        } else {
            (slider.upsideDown ? filled.setBottom(realHandle.center().y()) : filled.setTop(realHandle.center().y()));
        }
        painter.setBrush(enabled(slider) ? colour(ThemeColour::SliderFill) : colour(ThemeColour::SliderGroove));
        painter.drawRoundedRect(filled, thickness / 2, thickness / 2);
    }
    // The tick marks: one at every tick interval, above (or below) the groove, through the middle of whole pixels.
    if (slider.tickPosition != QSlider::NoTicks && slider.tickInterval > 0 && horizontal) {
        const RealPixels real(painter, slider.rect);
        const QRectF whole(real.rect());
        const QRectF realGroove = QRectF(real.map(groove));
        const QRectF realHandle = QRectF(real.map(handle));
        const qreal length = scaledSize(4);
        const qreal span = realGroove.width() - realHandle.width();
        // Flat ends: exactly as long as the mark, never half a pixel past them (as in Chrono Thumbnails 3.1.152).
        QPen tickPen(colour(ThemeColour::SliderTick), 1);
        tickPen.setCapStyle(Qt::FlatCap);
        painter.setPen(tickPen);
        for (int value = slider.minimum; value <= slider.maximum; value += slider.tickInterval) {
            const qreal x = qFloor(realGroove.left() + realHandle.width() / 2
                                   + QStyle::sliderPositionFromValue(slider.minimum, slider.maximum, value,
                                                                     qRound(span), slider.upsideDown))
                            + 0.5;
            if ((slider.tickPosition & QSlider::TicksAbove) != 0) {
                painter.drawLine(QPointF(x, whole.top()), QPointF(x, whole.top() + length));
            }
            if ((slider.tickPosition & QSlider::TicksBelow) != 0) {
                painter.drawLine(QPointF(x, whole.bottom() - length), QPointF(x, whole.bottom()));
            }
        }
    }
    // The handle, with a button_border outline.
    {
        const RealPixels real(painter, handle);
        fillAndOutline(painter, real.outline(), scaledSize(2), colour(ThemeColour::SliderHandle),
                       hasFocusOrHover(slider) ? colour(ThemeColour::Focus) : colour(ThemeColour::ButtonBorder));
    }
}

void paintSpinBox(const QStyle& style, const QStyleOptionSpinBox& box, QPainter& painter, const QWidget* widget)
{
    // A field: a base fill and a field_border outline (focus while it has the keyboard); the arrows in icon colour.
    paintField(box, painter, true);
    const QColor arrows = enabled(box) ? colour(ThemeColour::Icon) : colour(ThemeColour::DisabledText);
    const QRect up = style.subControlRect(QStyle::CC_SpinBox, &box, QStyle::SC_SpinBoxUp, widget);
    const QRect down = style.subControlRect(QStyle::CC_SpinBox, &box, QStyle::SC_SpinBoxDown, widget);
    if (!up.isEmpty()) {
        const RealPixels real(painter, up);
        paintArrow(painter, QRectF(real.rect()), Qt::UpArrow, arrows);
    }
    if (!down.isEmpty()) {
        const RealPixels real(painter, down);
        paintArrow(painter, QRectF(real.rect()), Qt::DownArrow, arrows);
    }
}

} // namespace

bool paintThemedPrimitive(QStyle::PrimitiveElement element, const QStyleOption* option, QPainter* painter,
                          const QWidget* widget)
{
    if (option == nullptr || painter == nullptr) {
        return false;
    }
    switch (element) {
    case QStyle::PE_PanelButtonCommand:
    case QStyle::PE_PanelButtonBevel:
        paintButton(*option, *painter);
        return true;
    case QStyle::PE_PanelLineEdit:
        // A field inside a dropdown or a number box keeps the outline its parent draws.
        if (widget != nullptr && qobject_cast<const QWidget*>(widget->parentWidget()) != nullptr
            && (widget->parentWidget()->inherits("QComboBox") || widget->parentWidget()->inherits("QAbstractSpinBox"))) {
            return false;
        }
        paintField(*option, *painter, true);
        return true;
    case QStyle::PE_FrameLineEdit:
        paintField(*option, *painter, false);
        return true;
    case QStyle::PE_Frame:
        paintFrame(*option, *painter,
                   qobject_cast<const QAbstractItemView*>(widget) != nullptr ? ThemeColour::ViewBorder : ThemeColour::Frame);
        return true;
    case QStyle::PE_FrameGroupBox:
    case QStyle::PE_FrameTabWidget:
    case QStyle::PE_FrameMenu:
        paintFrame(*option, *painter, ThemeColour::Frame);
        return true;
    case QStyle::PE_IndicatorCheckBox:
    case QStyle::PE_IndicatorRadioButton:
    case QStyle::PE_IndicatorItemViewItemCheck:
        paintIndicator(element, *option, *painter);
        return true;
    default:
        return false;
    }
}

bool paintThemedControl(QStyle::ControlElement element, const QStyleOption* option, QPainter* painter,
                        const QWidget* /*widget*/)
{
    if (option == nullptr || painter == nullptr) {
        return false;
    }
    if (element == QStyle::CE_HeaderSection) {
        paintHeaderSection(*option, *painter);
        return true;
    }
    if (element == QStyle::CE_MenuItem) {
        const auto* item = qstyleoption_cast<const QStyleOptionMenuItem*>(option);
        if (item != nullptr && item->menuItemType == QStyleOptionMenuItem::Separator) {
            paintMenuSeparator(*option, *painter);
            return true;
        }
    }
    return false;
}

bool paintThemedComplex(const QStyle* style, QStyle::ComplexControl control, const QStyleOptionComplex* option,
                        QPainter* painter, const QWidget* widget)
{
    if (style == nullptr || option == nullptr || painter == nullptr) {
        return false;
    }
    if (const auto* box = qstyleoption_cast<const QStyleOptionSpinBox*>(option); control == QStyle::CC_SpinBox && box != nullptr) {
        paintSpinBox(*style, *box, *painter, widget);
        return true;
    }
    const auto* slider = qstyleoption_cast<const QStyleOptionSlider*>(option);
    if (slider == nullptr) {
        return false;
    }
    if (control == QStyle::CC_ScrollBar) {
        paintScrollBar(*style, *slider, *painter, widget);
        return true;
    }
    if (control == QStyle::CC_Slider) {
        paintSlider(*style, *slider, *painter, widget);
        return true;
    }
    return false;
}

} // namespace chrono_disk_map
