#pragma once

#include <QObject>
#include <QPointer>

class QBoxLayout;
class QWidget;

// --- Version ------------------------------------------------------------
// drawn_gap.h 1.0.38

// --- Version history ----------------------------------------------------
// v1.0.38: Initial release: the gap between controls beside each other, measured between what they draw

namespace chrono_disk_map {

// Keeps the spacing of a row so that the gap between two widgets beside each other runs from what the first draws
// to what the second draws (application-requirements.md, section 4 item 3, gaps E and F), at every scale. Measured
// after each layout and each drawing of the two, since Qt draws no widget while it lays out.
class DrawnGap : public QObject
{
public:
    DrawnGap(QBoxLayout* row, QWidget* before, QWidget* after, int atFullSize);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void askMeasuring();
    void measure();

    QBoxLayout* m_row;
    QPointer<QWidget> m_before;
    QPointer<QWidget> m_after;
    int m_atFullSize;
    bool m_asked = false;
    bool m_measuring = false;
};

} // namespace chrono_disk_map
