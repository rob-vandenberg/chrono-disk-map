#include "settings/drawn_column.h"

#include "settings/drawn_room.h"
#include "settings/program_scale.h"

#include <QMetaObject>
#include <QWidget>

#include <algorithm>

// --- Version ------------------------------------------------------------
// drawn_column.cpp 1.0.38

// --- Version history ----------------------------------------------------
// v1.0.38: Initial release: a column whose gaps run between what is drawn (application-requirements.md, section 4)

namespace chrono_disk_map {

void DrawnColumn::setGapAbove(int index, int atFullSize)
{
    m_gapAbove.insert(index, atFullSize);
    invalidate();
}

int DrawnColumn::gapAbove(int index) const
{
    return scaledSize(m_gapAbove.value(index, m_betweenRows));
}

QList<QLayoutItem*> DrawnColumn::shownItems() const
{
    QList<QLayoutItem*> items;
    for (int index = 0; index < count(); ++index)
        if (QLayoutItem* item = itemAt(index); !item->isEmpty())
            items.append(item);
    return items;
}

QList<int> DrawnColumn::askedHeights(bool smallest, int width) const
{
    QList<int> heights;
    for (QLayoutItem* item : shownItems()) {
        if (item->hasHeightForWidth())
            heights.append(item->heightForWidth(width));
        else
            heights.append(smallest ? item->minimumSize().height() : item->sizeHint().height());
    }
    return heights;
}

int DrawnColumn::heightFor(const QList<int>& heights) const
{
    const QMargins margins = contentsMargins();
    const QList<QLayoutItem*> items = shownItems();
    if (items.isEmpty())
        return margins.top() + margins.bottom();
    int drawnBottom = 0;  // the last row drawn by the item above
    for (qsizetype place = 0; place < items.size(); ++place) {
        const Room room = m_room.value(items.at(place));
        const int top = place == 0 ? (m_firstByBox ? margins.top() : margins.top() - room.above)
                                   : drawnBottom + 1 + gapAbove(indexOf(items.at(place))) - room.above;
        drawnBottom = top + heights.at(place) - 1 - room.below;
    }
    return drawnBottom + 1 + margins.bottom();
}

QSize DrawnColumn::sizeHint() const
{
    const QMargins margins = contentsMargins();
    const int width = QVBoxLayout::sizeHint().width();
    return {width, heightFor(askedHeights(false, width - margins.left() - margins.right()))};
}

QSize DrawnColumn::minimumSize() const
{
    const QMargins margins = contentsMargins();
    const int width = QVBoxLayout::minimumSize().width();
    return {width, heightFor(askedHeights(true, width - margins.left() - margins.right()))};
}

QSize DrawnColumn::maximumSize() const
{
    return {QVBoxLayout::maximumSize().width(), QLAYOUTSIZE_MAX};
}

int DrawnColumn::heightForWidth(int width) const
{
    const QMargins margins = contentsMargins();
    return heightFor(askedHeights(false, width - margins.left() - margins.right()));
}

DrawnColumn::Room DrawnColumn::measuredWidget(QWidget* widget)
{
    Room room;
    if (widget->isHidden())
        return room;
    // A widget with a layout of its own (the frame of a group) stands by its box: its outline is its edge
    if (widget->layout() != nullptr) {
        room.drawn = true;
        return room;
    }
    if (const std::optional<QMargins> inside = drawnRoomInside(widget)) {
        room.above = inside->top();
        room.below = inside->bottom();
        room.drawn = true;
    }
    return room;
}

void DrawnColumn::invalidate()
{
    QVBoxLayout::invalidate();
    askMeasuring();
}

void DrawnColumn::askMeasuring()
{
    if (m_measuringAsked)
        return;
    m_measuringAsked = true;
    QMetaObject::invokeMethod(this, &DrawnColumn::measure, Qt::QueuedConnection);
}

void DrawnColumn::measure()
{
    // Qt draws no widget while it is laid out: what the items draw is measured after each layout, and the column is
    // laid out again when it changed
    m_measuringAsked = false;
    bool changed = false;
    for (QLayoutItem* item : shownItems()) {
        Room room = measured(item);
        room.size = item->geometry().size();
        const Room before = m_room.value(item);
        if (room.above != before.above || room.below != before.below)
            changed = true;
        m_room.insert(item, room);
    }
    if (changed)
        invalidate();
}

DrawnColumn::Room DrawnColumn::measured(const QLayoutItem* item)
{
    if (QWidget* widget = item->widget())
        return measuredWidget(widget);
    Room room;
    const QLayout* layout = const_cast<QLayoutItem*>(item)->layout();
    if (layout == nullptr)
        return room;  // room left empty on purpose: it counts as drawn in full
    const QRect box = item->geometry();
    for (int index = 0; index < layout->count(); ++index) {
        const QLayoutItem* child = layout->itemAt(index);
        if (child->isEmpty())
            continue;
        const Room inside = measured(child);
        if (!inside.drawn)
            continue;
        const QRect childBox = child->widget() != nullptr ? child->widget()->geometry() : child->geometry();
        const int above = childBox.top() - box.top() + inside.above;
        const int below = box.bottom() - childBox.bottom() + inside.below;
        room.above = room.drawn ? std::min(room.above, above) : above;
        room.below = room.drawn ? std::min(room.below, below) : below;
        room.drawn = true;
    }
    return room;
}

void DrawnColumn::setGeometry(const QRect& rect)
{
    QLayout::setGeometry(rect);
    const QMargins margins = contentsMargins();
    const QList<QLayoutItem*> items = shownItems();
    const int left = rect.left() + margins.left();
    const int width = rect.width() - margins.left() - margins.right();
    QList<int> heights = askedHeights(false, width);

    // Room to spare goes to the items that grow, room short is taken from them, as far as they allow
    const int spare = rect.height() - heightFor(heights);
    if (spare != 0) {
        QList<int> weights;
        int total = 0;
        for (QLayoutItem* item : items) {
            const int stretchOf = stretch(indexOf(item));
            const bool grows = (item->expandingDirections() & Qt::Vertical) != 0;
            weights.append(stretchOf > 0 ? stretchOf : (grows ? 1 : 0));
            total += weights.last();
        }
        if (total > 0) {
            const QList<int> smallest = askedHeights(true, width);
            for (qsizetype place = 0; place < items.size(); ++place) {
                if (weights.at(place) == 0)
                    continue;
                const int largest = items.at(place)->maximumSize().height();
                heights[place] = std::clamp(heights.at(place) + spare * weights.at(place) / total, smallest.at(place),
                                            std::max(smallest.at(place), largest));
            }
        }
    }

    // Each item under the one above it, the gap between what they draw
    int drawnBottom = 0;
    bool resized = false;
    for (qsizetype place = 0; place < items.size(); ++place) {
        const Room room = m_room.value(items.at(place));
        const int top = place == 0
            ? rect.top() + (m_firstByBox ? margins.top() : margins.top() - room.above)
            : drawnBottom + 1 + gapAbove(indexOf(items.at(place))) - room.above;
        items.at(place)->setGeometry(QRect(left, top, width, heights.at(place)));
        drawnBottom = top + heights.at(place) - 1 - room.below;
        if (items.at(place)->geometry().size() != room.size)
            resized = true;
    }
    // What an item draws depends on its size: measured again at the new one
    if (resized)
        askMeasuring();
}

} // namespace chrono_disk_map
