#pragma once

#include <QWidget>

// --- Version ------------------------------------------------------------
// log_console.h 0.2.17

// --- Version history ----------------------------------------------------
// v0.2.17: Initial release

class QAction;
class QPlainTextEdit;

// The tool window "Chrono Disk Map Log Console" (SPECIFICATION.md 15.1): one line per event, newest last, each with
// its time; "Trash log" empties it, "Dismiss console" closes it.
class LogConsole : public QWidget
{
    Q_OBJECT

public:
    explicit LogConsole(QWidget* parent = nullptr);

    // Adds a line; with popUp, a hidden console opens ("Popup log console on event", 14.3)
    void addLine(const QString& text, bool popUp);
    QStringList lines() const;
    QAction* trashAction = nullptr;
    QAction* dismissAction = nullptr;

private:
    QPlainTextEdit* m_text = nullptr;
};
