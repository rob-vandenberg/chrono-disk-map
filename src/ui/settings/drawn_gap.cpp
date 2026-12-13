#include "settings/drawn_gap.h"

#include "settings/drawn_room.h"
#include "settings/program_scale.h"

#include <QBoxLayout>
#include <QEvent>
#include <QWidget>

#include <algorithm>

// --- Version ------------------------------------------------------------
// drawn_gap.cpp 1.0.38

// --- Version history ----------------------------------------------------
// v1.0.38: Initial release: the gap between controls beside each other, measured between what they draw

namespace chrono_disk_map {

DrawnGap::DrawnGap(QBoxLayout* row, QWidget* before, QWidget* after, int atFullSize)
    : QObject(row)
    , m_row(row)
    , m_before(before)
    , m_after(after)
    , m_atFullSize(atFullSize)
{
    whenScaled(this, [this] {
        m_row->setSpacing(scaledSize(m_atFullSize));
        askMeasuring();
    });
    before->installEventFilter(this);
    after->installEventFilter(this);
}

bool DrawnGap::eventFilter(QObject* watched, QEvent* event)
{
    switch (event->type()) {
    case QEvent::Resize:
    case QEvent::Show:
    case QEvent::Paint:  // a new text draws from another first letter
        if (!m_measuring)
            askMeasuring();
        break;
    default:
        break;
    }
    return QObject::eventFilter(watched, event);
}

void DrawnGap::askMeasuring()
{
    if (m_asked)
        return;
    m_asked = true;
    QMetaObject::invokeMethod(this, &DrawnGap::measure, Qt::QueuedConnection);
}

void DrawnGap::measure()
{
    m_asked = false;
    if (m_before.isNull() || m_after.isNull())
        return;
    m_measuring = true;
    const std::optional<QMargins> before = drawnRoomInside(m_before);
    const std::optional<QMargins> after = drawnRoomInside(m_after);
    m_measuring = false;
    const int empty = (before ? before->right() : 0) + (after ? after->left() : 0);
    const int spacing = std::max(0, scaledSize(m_atFullSize) - empty);
    if (spacing != m_row->spacing())
        m_row->setSpacing(spacing);
}

} // namespace chrono_disk_map
