#pragma once

#include <QWidget>

// --- Version ------------------------------------------------------------
// log_console.h 0.3.23

// --- Version history ----------------------------------------------------
// v0.3.23: The console never opens by itself; it tells how many lines it holds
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

    // Adds a line; the console never opens by itself: the sign in the status bar tells there is something to read
    void addLine(const QString& text);
    QStringList lines() const;
    int lineCount() const;

signals:
    void lineCountChanged(int count);

public:
    QAction* trashAction = nullptr;
    QAction* dismissAction = nullptr;

private:
    QPlainTextEdit* m_text = nullptr;
};
