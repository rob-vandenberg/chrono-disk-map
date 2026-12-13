#pragma once

#include "fixed_dialog.h"

#include <QKeySequence>

// --- Version ------------------------------------------------------------
// key_capture_dialog.h 1.0.43

// --- Version history ----------------------------------------------------
// v1.0.43: Initial release (application-requirements.md 19.3)

namespace chrono_disk_map {

// "Press the new key" (application-requirements.md 19.3): waits for one key, with or without Shift, Ctrl, Alt or
// Meta; one of those alone is no key. Esc cancels, so Esc can never be given to an action.
class KeyCaptureDialog : public FixedDialog
{
    Q_OBJECT

public:
    KeyCaptureDialog(const QString& actionName, QWidget* parent = nullptr);

    // The key pressed; empty after Cancel or Esc
    QKeySequence key() const { return m_key; }

protected:
    bool event(QEvent* event) override;

private:
    QKeySequence m_key;
};

} // namespace chrono_disk_map
