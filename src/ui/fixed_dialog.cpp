#include "fixed_dialog.h"

#include "settings/program_scale.h"

#include <QGuiApplication>
#include <QLayout>
#include <QScreen>
#include <QTimer>

// --- Version ------------------------------------------------------------
// fixed_dialog.cpp 1.0.42

// --- Version history ----------------------------------------------------
// v1.0.42: Wrapped text gets the height it needs at the dialog's width; never higher than the screen
// v1.0.31: Copied whole from Chrono IP Scanner 1.5.131
// v0.0.22: The centring shared with the windows
// v0.0.9: Initial release

namespace chrono_disk_map {

void centreOnMainWindow(QWidget* shown)
{
    const QWidget* main = shown->parentWidget() != nullptr ? shown->parentWidget()->window() : nullptr;
    QRect over;
    if (main != nullptr && main->isVisible() && !main->isMinimized()) {
        over = main->frameGeometry();
    } else if (const QScreen* screen = QGuiApplication::primaryScreen()) {
        over = screen->availableGeometry();
    }
    if (!over.isValid()) {
        return;
    }
    // Its outer size, title bar included, once it is on screen; before that only its inside size is known, so it is
    // centred again as soon as it shows, at its final size.
    const QSize outer = shown->isVisible() ? shown->frameGeometry().size() : shown->size();
    shown->move(over.center() - QPoint(outer.width() / 2, outer.height() / 2));
    if (!shown->isVisible()) {
        QTimer::singleShot(0, shown, [shown] {
            if (shown->isVisible()) {
                centreOnMainWindow(shown);
            }
        });
    }
}

FixedDialog::FixedDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowFlags(Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);
    // Its size is what its contents ask at the scale in use: larger when scaled up, smaller when scaled down.
    whenScaled(this, [this] {
        if (isVisible()) {
            QMetaObject::invokeMethod(this, &FixedDialog::fitAndCentre, Qt::QueuedConnection);
        }
    });
}

void FixedDialog::showEvent(QShowEvent* event)
{
    fitAndCentre();
    QDialog::showEvent(event);
}

void FixedDialog::fitAndCentre()
{
    if (layout() != nullptr) {
        layout()->activate();
    }
    // Text that wraps (a long path, a date) gets the height it needs at the dialog's width, never a guess; never
    // higher than the screen
    QSize size = sizeHint();
    if (layout() != nullptr && layout()->hasHeightForWidth()) {
        size.setHeight(layout()->totalHeightForWidth(size.width()));
    }
    if (const QScreen* screen = this->screen())
        size = size.boundedTo(screen->availableGeometry().size());
    setFixedSize(size);
    centreOnMainWindow(this);
}

} // namespace chrono_disk_map
