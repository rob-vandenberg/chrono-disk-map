#include "ui/status_progress.h"

#include <QPainter>
#include <algorithm>

// --- Version ------------------------------------------------------------
// status_progress.cpp 0.1.13

// --- Version history ----------------------------------------------------
// v0.1.13: The text's alignment, for the view's status (filtering)
// v0.0.12: Initial release

StatusProgress::StatusProgress(QWidget* parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
}

void StatusProgress::setStatus(const QString& text, double progress)
{
    if (text == m_text && progress == m_progress)
        return;
    m_text = text;
    m_progress = progress;
    update();
}

void StatusProgress::setAlignment(Qt::Alignment alignment)
{
    m_alignment = alignment;
    update();
}

QSize StatusProgress::sizeHint() const
{
    return QSize(fontMetrics().horizontalAdvance(m_text) + 8, fontMetrics().height() + 2);
}

void StatusProgress::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    const QRect textArea = rect().adjusted(2, 0, -2, 0);
    const Qt::Alignment alignment = m_alignment;
    if (m_progress < 0) {
        painter.setPen(palette().color(QPalette::WindowText));
        painter.drawText(textArea, alignment, m_text);
        return;
    }
    const int filled = static_cast<int>(width() * std::clamp(m_progress, 0.0, 1.0) + 0.5);
    const QRect bar(0, 0, filled, height());
    painter.fillRect(bar, palette().color(QPalette::Highlight));
    // The text twice, each clipped to its own part: over the bar and beyond it
    painter.save();
    painter.setClipRect(bar);
    painter.setPen(palette().color(QPalette::HighlightedText));
    painter.drawText(textArea, alignment, m_text);
    painter.restore();
    painter.setClipRect(QRect(filled, 0, width() - filled, height()));
    painter.setPen(palette().color(QPalette::WindowText));
    painter.drawText(textArea, alignment, m_text);
}
