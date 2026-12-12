#include "settings/theme_painter.h"

#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "settings/theme.h"

#include <QAbstractItemView>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>
#include <QWidget>

// --- Version ------------------------------------------------------------
// theme_painter.cpp 1.0.28

// --- Version history ----------------------------------------------------
// v1.0.28: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 9.3.4, 10.3)
// v1.5.131: Initial release: the parts Fusion would shade itself, drawn from the named colours (changelist CO)

namespace chrono_disk_map {

namespace {

constexpr int buttonRounding = 3;
constexpr int fieldRounding = 3;
constexpr int indicatorRounding = 2;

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

// Draws in device pixels: a painter enlarged or reduced (the copier of ScaledStyle) is undone for the drawing, so a
// one-pixel line stays one whole pixel. The rectangle given is in the painter's own coordinates.
class RealPixels
{
public:
    RealPixels(QPainter& painter, const QRect& rect)
        : m_painter(painter)
        , m_rect(painter.transform().mapRect(QRectF(rect)).toAlignedRect())
    {
        m_painter.save();
        m_painter.resetTransform();
        m_painter.setRenderHint(QPainter::Antialiasing);
    }
    ~RealPixels() { m_painter.restore(); }
    RealPixels(const RealPixels&) = delete;
    RealPixels& operator=(const RealPixels&) = delete;

    [[nodiscard]] QRect rect() const { return m_rect; }
    // The rectangle moved in by half a pixel on each side: a 1 pixel pen on it covers whole pixels.
    [[nodiscard]] QRectF outline() const { return QRectF(m_rect).adjusted(0.5, 0.5, -0.5, -0.5); }

private:
    QPainter& m_painter;
    QRect m_rect;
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
    const QRect handle = style.subControlRect(QStyle::CC_ScrollBar, &bar, QStyle::SC_ScrollBarSlider, widget);
    const QRect less = style.subControlRect(QStyle::CC_ScrollBar, &bar, QStyle::SC_ScrollBarSubLine, widget);
    const QRect more = style.subControlRect(QStyle::CC_ScrollBar, &bar, QStyle::SC_ScrollBarAddLine, widget);
    const bool horizontal = bar.orientation == Qt::Horizontal;
    const QColor arrows = enabled(bar) ? colour(ThemeColour::Icon) : colour(ThemeColour::DisabledText);
    {
        const RealPixels real(painter, bar.rect);
        painter.setPen(Qt::NoPen);
        painter.setBrush(colour(ThemeColour::ScrollbarGroove));
        painter.drawRect(QRectF(real.rect()));
    }
    if (!less.isEmpty()) {
        const RealPixels real(painter, less);
        paintArrow(painter, QRectF(real.rect()), horizontal ? Qt::LeftArrow : Qt::UpArrow, arrows);
    }
    if (!more.isEmpty()) {
        const RealPixels real(painter, more);
        paintArrow(painter, QRectF(real.rect()), horizontal ? Qt::RightArrow : Qt::DownArrow, arrows);
    }
    if (!handle.isEmpty() && bar.maximum > bar.minimum) {
        const RealPixels real(painter, handle);
        const bool active = (bar.activeSubControls & QStyle::SC_ScrollBarSlider) != 0
                            && (bar.state & (QStyle::State_MouseOver | QStyle::State_Sunken)) != 0;
        const QRectF shown = QRectF(real.rect()).adjusted(scaledSize(2), scaledSize(2), -scaledSize(2), -scaledSize(2));
        painter.setPen(Qt::NoPen);
        painter.setBrush(active ? colour(ThemeColour::ScrollbarHandleHover) : colour(ThemeColour::ScrollbarHandle));
        const qreal rounding = qMin(shown.width(), shown.height()) / 2;
        painter.drawRoundedRect(shown, rounding, rounding);
    }
}

void paintSliderGroove(const QStyle& style, const QStyleOptionSlider& slider, QPainter& painter, const QWidget* widget)
{
    const QRect groove = style.subControlRect(QStyle::CC_Slider, &slider, QStyle::SC_SliderGroove, widget);
    const RealPixels real(painter, groove);
    QRectF area(real.rect());
    // A groove of 4 pixels at 100%, in the middle of the place Fusion gives it.
    const qreal thickness = scaledSize(4);
    if (slider.orientation == Qt::Horizontal) {
        area = QRectF(area.left(), area.center().y() - thickness / 2, area.width(), thickness);
    } else {
        area = QRectF(area.center().x() - thickness / 2, area.top(), thickness, area.height());
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(colour(ThemeColour::SliderGroove));
    painter.drawRoundedRect(area, thickness / 2, thickness / 2);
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
    const auto* slider = qstyleoption_cast<const QStyleOptionSlider*>(option);
    if (style == nullptr || slider == nullptr || painter == nullptr) {
        return false;
    }
    if (control == QStyle::CC_ScrollBar) {
        paintScrollBar(*style, *slider, *painter, widget);
        return true;
    }
    if (control == QStyle::CC_Slider && (slider->subControls & QStyle::SC_SliderGroove) != 0) {
        paintSliderGroove(*style, *slider, *painter, widget);
    }
    return false;
}

} // namespace chrono_disk_map
