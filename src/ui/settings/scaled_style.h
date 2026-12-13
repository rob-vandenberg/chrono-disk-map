#pragma once

#include <QProxyStyle>

// --- Version ------------------------------------------------------------
// scaled_style.h 1.0.41

// --- Version history ----------------------------------------------------
// v1.0.41: Copied whole from Chrono IP Scanner (scaled_style 1.5.134): the whole slider in the named colours
//          slider_fill, slider_handle and slider_tick; a slider as tall as its handle reaches (10.3, 9.3)
// v1.0.28: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 9.3.4, 10.3)
// v1.1.64: styleHint: a dropdown's list opens below it
// v0.0.3: Initial release, adapted from Chrono Rename

class QStyleOptionSlider;

namespace chrono_disk_map {

// UI scaling scales everything, not only the words: the circles and boxes, the padding of
// buttons and dropdowns, the slider, the scroll bars, the spacing and the
// margins are all as large as the scale in use says. A layer over the style
// the program draws with, so whatever fits at 100% fits at every scale. It
// asks the scale in use each time, so a change takes effect at once.
class ScaledStyle : public QProxyStyle
{
    Q_OBJECT

public:
    explicit ScaledStyle(QStyle* underneath);

    // A dropdown's list opens below it, not over it around the chosen item (the owner, 2 December 2026).
    int styleHint(StyleHint hint, const QStyleOption* option = nullptr, const QWidget* widget = nullptr,
                  QStyleHintReturn* returnData = nullptr) const override;
    int pixelMetric(PixelMetric metric, const QStyleOption* option = nullptr,
                    const QWidget* widget = nullptr) const override;
    int layoutSpacing(QSizePolicy::ControlType first, QSizePolicy::ControlType second,
                      Qt::Orientation orientation, const QStyleOption* option = nullptr,
                      const QWidget* widget = nullptr) const override;
    QSize sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& contents,
                           const QWidget* widget) const override;
    QRect subControlRect(ComplexControl control, const QStyleOptionComplex* option, SubControl part,
                         const QWidget* widget = nullptr) const override;
    QRect subElementRect(SubElement element, const QStyleOption* option,
                         const QWidget* widget = nullptr) const override;
    SubControl hitTestComplexControl(ComplexControl control, const QStyleOptionComplex* option,
                                     const QPoint& position, const QWidget* widget = nullptr) const override;
    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter,
                       const QWidget* widget = nullptr) const override;
    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                     const QWidget* widget = nullptr) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex* option, QPainter* painter,
                            const QWidget* widget = nullptr) const override;
    void drawItemText(QPainter* painter, const QRect& rect, int alignment, const QPalette& palette, bool enabled,
                      const QString& text, QPalette::ColorRole textRole = QPalette::NoRole) const override;
    QIcon standardIcon(StandardPixmap icon, const QStyleOption* option = nullptr,
                       const QWidget* widget = nullptr) const override;

private:
    // A slider grows until its handle fits inside it.
    QSize roomForTheHandle(const QStyleOptionSlider& slider, QSize size, const QWidget* widget) const;
    QSize scaledSizeFromContents(ContentsType type, const QStyleOption* option, const QSize& contents,
                                 const QWidget* widget) const;
};

// While the style is asked at 100%, to be scaled as a whole afterwards.
bool isMeasuringAtFullSize();
// How much larger than it says a control is drawn at this moment; 1 when it is drawn as it is.
double drawnScale();

} // namespace chrono_disk_map
