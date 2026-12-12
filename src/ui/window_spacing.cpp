#include "window_spacing.h"

#include "settings/program_scale.h"

#include <QApplication>
#include <QBoxLayout>
#include <QDialogButtonBox>
#include <QEvent>
#include <QLabel>
#include <QLayout>
#include <QMessageBox>
#include <QScreen>
#include <QSpacerItem>

#include <algorithm>

// --- Version ------------------------------------------------------------
// window_spacing.cpp 1.0.35

// --- Version history ----------------------------------------------------
// v1.0.35: A message box's text as wide as at 100%, scaled: Qt's 500 pixel wrap width did not scale
// v1.0.30: Copied whole from Chrono IP Scanner 1.5.131 (APPLICATION-REQUIREMENTS.md 2.5, application-requirements.md 10.4)
// v1.1.66: Initial release

namespace chrono_disk_map {

namespace {

constexpr int edge = 12;          // pixels at 100%, on all four sides
constexpr int aboveButtons = 24; // pixels at 100%, above the row of buttons
// Qt wraps a message box's text once the box would pass 500 pixels, or half the screen (its softLimit), which does not
// scale: at 200% the text got half the room it has at 100%.
constexpr int textWrapsAt = 500;  // pixels at 100%, the whole box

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
    // Above 100%, a text Qt wraps gets the width it has at 100%, scaled, never more than Qt allows on this screen (its
    // hardLimit). Qt sizes the box itself as it shows and at each layout request, after this filter, and keeps to the
    // label's minimum width. Below 100% Qt still wraps at 500 pixels: it never makes a box with wrapped text narrower.
    static void scaleTextWidth(QMessageBox* box)
    {
        auto* label = box->findChild<QLabel*>(QStringLiteral("qt_msgbox_label"));
        if (label == nullptr) {
            return;
        }
        label->setMinimumWidth(0);
        QLayout* layout = box->layout();
        const QScreen* screen = box->screen();
        const int screenWidth = screen != nullptr ? screen->availableGeometry().width() : 1920;
        const int qtWrapsAt = std::min(screenWidth / 2, textWrapsAt);
        const int largest = screenWidth <= 1024 ? screenWidth : std::min(screenWidth - 480, 1000);
        const int wrapsAt = std::min(qtWrapsAt * programScale() / 100, largest);
        if (wrapsAt <= qtWrapsAt) {
            return;
        }
        label->setWordWrap(false);
        layout->activate();
        const int whole = layout->totalMinimumSize().width();
        if (whole <= qtWrapsAt) {
            return;
        }
        const int natural = label->minimumSizeHint().width();
        label->setMinimumWidth(std::min(natural, wrapsAt - (whole - natural)));
    }

    static void space(QMessageBox* box)
    {
        QLayout* layout = box->layout();
        const int margin = scaledSize(edge);
        layout->setContentsMargins(margin, margin, margin, margin);
        scaleTextWidth(box);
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
