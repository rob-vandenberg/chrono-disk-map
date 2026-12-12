#pragma once

#include <QDialog>

// --- Version ------------------------------------------------------------
// about_box.h 1.0.34

// --- Version history ----------------------------------------------------
// v1.0.34: Copied from Chrono IP Scanner 1.5.131 for Chrono Disk Map
// v1.4.127: The colours of its own theme, and a scroll bar beside the licence text (changelist CM)
// v0.0.29: Check for update uses the update of Part A section 11; its answers shown in the box
// v0.0.12: Initial release

class QLabel;
class QPlainTextEdit;
class QPushButton;
class QScrollBar;
class QSettings;

namespace chrono_disk_map {

class Updater;

// Help > About... and F1 (REQUIREMENTS.md, Part A section 10, B12): a window, not a dialog box, since it holds the
// licence text: it can be resized and comes back at its size and place.
class AboutBox : public QDialog
{
    Q_OBJECT

public:
    AboutBox(QSettings& settings, Updater& updater, QWidget* parent = nullptr);

    QString licenceText() const;
    QPushButton* checkButton() const { return m_check; }
    // The update check's answer: checking, up to date, GitHub not reached, not installed from a package.
    QLabel* answerLabel() const { return m_answer; }

protected:
    void done(int result) override;
    // A change of the theme shows the box in its own colours of that theme; Home and End scroll the licence text.
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void showAnswer();
    // The colours of APPLICATION-REQUIREMENTS.md section 6, light or dark as the program is shown, at the scale in use.
    void showColors();

    QSettings& m_settings;
    Updater& m_updater;
    QPlainTextEdit* m_licence;
    QScrollBar* m_scrollBar;
    QPushButton* m_check;
    QLabel* m_answer;
};

} // namespace chrono_disk_map
