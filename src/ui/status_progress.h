#pragma once

#include <QString>
#include <QWidget>

// --- Version ------------------------------------------------------------
// status_progress.h 0.1.13

// --- Version history ----------------------------------------------------
// v0.1.13: The text's alignment, for the view's status (filtering)
// v0.0.12: Initial release

// The master status in the status bar (SPECIFICATION.md 2.4): its text, and while a scan of known size runs, a bar
// in the theme's selection colour that fills it from left to right. The text stays readable: in the selected-text
// colour over the bar, in the normal colour beyond it.
class StatusProgress : public QWidget
{
    Q_OBJECT

public:
    explicit StatusProgress(QWidget* parent = nullptr);

    QString text() const { return m_text; }
    double progress() const { return m_progress; }
    // progress 0 to 1 fills the bar that far; below 0 shows no bar
    void setStatus(const QString& text, double progress);
    void setAlignment(Qt::Alignment alignment);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_text;
    double m_progress = -1;
    Qt::Alignment m_alignment = Qt::AlignLeft | Qt::AlignVCenter;
};
