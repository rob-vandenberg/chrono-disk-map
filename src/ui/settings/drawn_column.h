#pragma once

#include <QHash>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// drawn_column.h 1.0.38

// --- Version history ----------------------------------------------------
// v1.0.38: Initial release: a column whose gaps run between what is drawn (application-requirements.md, section 4)

namespace chrono_disk_map {

// A column of a settings page whose gaps are measured from the edge of the text or control as it is drawn, not from
// the widgets' boxes (application-requirements.md, section 4 item 3). The vertical margins run from the edge of the
// layout to the first and last thing drawn; the horizontal margins to the items' boxes. Items keep the height they
// ask for; boxes may overlap where the room drawn inside them is larger than the gap.
class DrawnColumn : public QVBoxLayout
{
public:
    DrawnColumn() = default;

    // The gap above the item at index, at 100%; the gap above an item not named is betweenRows
    void setGapAbove(int index, int atFullSize);
    void setBetweenRows(int atFullSize) { m_betweenRows = atFullSize; }
    // The first item stands by its box at the top, not by what it draws (the first heading of a page)
    void setFirstByBox(bool byBox) { m_firstByBox = byBox; }
    // What the items draw measured now, outside any layout (also done by itself after each layout)
    void measureNow() { measure(); }

    QSize sizeHint() const override;
    QSize minimumSize() const override;
    QSize maximumSize() const override;
    int heightForWidth(int width) const override;
    int minimumHeightForWidth(int width) const override { return heightForWidth(width); }
    void setGeometry(const QRect& rect) override;
    void invalidate() override;

private:
    struct Room {
        int above = 0;  // empty rows inside the box above what is drawn
        int below = 0;  // empty rows inside the box below what is drawn
        bool drawn = false;
        QSize size;     // the size of the box when it was measured
    };

    int gapAbove(int index) const;
    // The height from the top of the layout to its bottom, for these heights of the items
    int heightFor(const QList<int>& heights) const;
    // The height each shown item asks for, at this width of the column's inside
    QList<int> askedHeights(bool smallest, int width) const;
    QList<QLayoutItem*> shownItems() const;
    static Room measured(const QLayoutItem* item);
    static Room measuredWidget(QWidget* widget);
    void askMeasuring();
    void measure();

    QHash<int, int> m_gapAbove;
    int m_betweenRows = 6;
    bool m_firstByBox = false;
    QHash<const QLayoutItem*, Room> m_room;  // as drawn when last measured
    bool m_measuringAsked = false;
};

} // namespace chrono_disk_map
