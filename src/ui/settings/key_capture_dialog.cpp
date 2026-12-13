#include "settings/key_capture_dialog.h"

#include <QDialogButtonBox>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// key_capture_dialog.cpp 1.0.43

// --- Version history ----------------------------------------------------
// v1.0.43: Initial release (application-requirements.md 19.3)

namespace chrono_disk_map {

KeyCaptureDialog::KeyCaptureDialog(const QString& actionName, QWidget* parent)
    : FixedDialog(parent)
{
    setWindowTitle(tr("Press the new key"));
    auto* text = new QLabel(tr("Press a key for \"%1\"").arg(actionName));
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel);
    // Every key goes to the dialog box, Space and Enter too: the button takes no keyboard focus
    for (QPushButton* button : buttons->findChildren<QPushButton*>()) {
        button->setFocusPolicy(Qt::NoFocus);
        button->setAutoDefault(false);
    }
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(text);
    layout->addWidget(buttons);
}

bool KeyCaptureDialog::event(QEvent* event)
{
    // Before Qt uses Tab to move the focus, Enter to press a button or a key as a shortcut
    if (event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyPress) {
        auto* key = static_cast<QKeyEvent*>(event);
        switch (key->key()) {
        case Qt::Key_Escape:
            if (event->type() == QEvent::KeyPress)
                reject();
            return true;
        case Qt::Key_Shift:
        case Qt::Key_Control:
        case Qt::Key_Alt:
        case Qt::Key_AltGr:
        case Qt::Key_Meta:
        case Qt::Key_Super_L:
        case Qt::Key_Super_R:
        case Qt::Key_Hyper_L:
        case Qt::Key_Hyper_R:
        case Qt::Key_unknown:
            // Shift, Ctrl, Alt or Meta alone is no key (19.3 item 3)
            event->accept();
            return true;
        default:
            break;
        }
        if (event->type() == QEvent::KeyPress) {
            m_key = QKeySequence(key->keyCombination());
            accept();
        } else {
            event->accept();
        }
        return true;
    }
    return FixedDialog::event(event);
}

} // namespace chrono_disk_map
