#include "window_spacing.h"

#include "settings/program_scale.h"

#include <QApplication>
#include <QBoxLayout>
#include <QDialogButtonBox>
#include <QEvent>
#include <QLayout>
#include <QMessageBox>
#include <QSpacerItem>

#include <algorithm>

// --- Version ------------------------------------------------------------
// window_spacing.cpp 1.0.30

// --- Version history ----------------------------------------------------
// v1.0.30: Copied whole from Chrono IP Scanner 1.5.131 (APPLICATION-REQUIREMENTS.md 2.5, application-requirements.md 10.4)
// v1.1.66: Initial release

namespace chrono_disk_map {

namespace {

constexpr int edge = 12;          // pixels at 100%, on all four sides
constexpr int aboveButtons = 24; // pixels at 100%, above the row of buttons

class MessageBoxSpacing : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        auto* box = qobject_cast<QMessageBox*>(watched);
        if (box != nullptr && event->type() == QEvent::Show && box->layout() != nullptr) {
            space(box);
        }
        return QObject::eventFilter(watched, event);
    }

private:
    static void space(QMessageBox* box)
    {
        QLayout* layout = box->layout();
        const int margin = scaledSize(edge);
        layout->setContentsMargins(margin, margin, margin, margin);
        auto* buttons = box->findChild<QDialogButtonBox*>();
        if (buttons == nullptr) {
            return;
        }
        // Qt lays the box out itself: the room above its buttons is measured and made 24 pixels.
        buttons->setContentsMargins(0, 0, 0, 0);
        layout->activate();
        int lowest = -1;
        for (QWidget* each : box->findChildren<QWidget*>(Qt::FindDirectChildrenOnly)) {
            if (each != buttons && each->isVisibleTo(box) && each->geometry().bottom() < buttons->geometry().top()) {
                lowest = std::max(lowest, each->geometry().bottom());
            }
        }
        if (lowest >= 0) {
            const int gap = buttons->geometry().top() - lowest - 1;
            buttons->setContentsMargins(0, std::max(0, scaledSize(aboveButtons) - gap), 0, 0);
            layout->activate();
            box->adjustSize();
        }
    }
};

} // namespace

void applySpacingStandard(QBoxLayout* windowLayout)
{
    // Before the last item (the buttons): room that makes 24 together with the layout's own spacing, which Qt puts on
    // one side of a spacer only.
    auto* room = new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Fixed);
    windowLayout->insertSpacerItem(windowLayout->count() - 1, room);
    whenScaled(windowLayout, [windowLayout, room] {
        const int margin = scaledSize(edge);
        windowLayout->setContentsMargins(margin, margin, margin, margin);
        room->changeSize(0, std::max(0, scaledSize(aboveButtons) - std::max(windowLayout->spacing(), 0)),
                         QSizePolicy::Minimum, QSizePolicy::Fixed);
        windowLayout->invalidate();
    });
}

void spaceMessageBoxes()
{
    static auto* filter = new MessageBoxSpacing(qApp);
    qApp->installEventFilter(filter);
}

} // namespace chrono_disk_map
