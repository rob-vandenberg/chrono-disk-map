#include "settings/drawn_room.h"

#include <QImage>
#include <QWidget>

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// drawn_room.cpp 1.0.38

// --- Version history ----------------------------------------------------
// v1.0.38: Initial release: the empty room inside a widget's box around what it draws

namespace chrono_disk_map {

std::optional<QMargins> drawnRoomInside(QWidget* widget)
{
    if (widget->isHidden() || widget->width() <= 0 || widget->height() <= 0)
        return std::nullopt;
    widget->ensurePolished();
    const qreal ratio = widget->devicePixelRatioF();
    QImage image((QSizeF(widget->size()) * ratio).toSize(), QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(ratio);
    image.fill(Qt::transparent);
    // Only what the widget draws itself: no background, no children
    widget->render(&image, QPoint(), QRegion(), QWidget::RenderFlags());
    int top = -1;
    int bottom = -1;
    int left = image.width();
    int right = -1;
    for (int row = 0; row < image.height(); ++row) {
        const auto* pixels = reinterpret_cast<const QRgb*>(image.constScanLine(row));
        for (int column = 0; column < image.width(); ++column) {
            if (qAlpha(pixels[column]) == 0)
                continue;
            if (top < 0)
                top = row;
            bottom = row;
            left = std::min(left, column);
            right = std::max(right, column);
        }
    }
    if (top < 0)
        return std::nullopt;
    const auto logical = [ratio](int pixels) { return int(std::floor(pixels / ratio)); };
    return QMargins(logical(left), logical(top), logical(image.width() - 1 - right),
                    logical(image.height() - 1 - bottom));
}

} // namespace chrono_disk_map
