// SPDX-License-Identifier: AGPL-3.0-only
//
// CAboutBox, the About window of every Chrono program.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#include "c_about_box.h"

#include <QApplication>
#include <QEvent>
#include <QFile>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QTextCursor>
#include <QVBoxLayout>

#include <cmath>
#include <utility>

// --- Version ------------------------------------------------------------
// c_about_box.cpp 1.0.0

// --- Version history ----------------------------------------------------
// 1.0.0: Initial release, written from the application requirements, chapter 16

namespace {

// Chapter 16.1, every size at 100%.
constexpr qreal points = 11.0;           // the window's text
constexpr qreal firstLineTimes = 1.4;    // the first line is bold at 1.4 x 11 pt
constexpr int margin = 18;
constexpr int iconSize = 80;
constexpr int iconGap = 18;              // from the icon to the text lines, and from the icon to the license field
constexpr int fieldWidth = 580;          // the license field with its 1 px border
constexpr int fieldHeight = 286;
constexpr int fieldBorder = 1;           // a 1 px line at every scale
constexpr int fieldPadding = 12;
constexpr int barGap = 6;
constexpr int barWidth = 18;
constexpr int aboveButtons = 24;
constexpr int checkWidth = 150;
constexpr int closeWidth = 100;
constexpr int buttonHeight = 36;
constexpr int answerGap = 16;
constexpr int answerWidth = 320;
constexpr int contentWidth = 640;        // the first and least size of the window's content
constexpr int contentHeight = 480;

std::function<int(int)>& scaling()
{
    static std::function<int(int)> function;
    return function;
}

std::function<QColor()>& frameColourFunction()
{
    static std::function<QColor()> function;
    return function;
}

qreal& frameRadius()
{
    static qreal radius = 4.0;
    return radius;
}

QColor frameColour(const QPalette& palette)
{
    if (frameColourFunction())
        return frameColourFunction()();
    const bool dark = palette.color(QPalette::Window).lightness() < 128;
    return dark ? QColor(0x30, 0x33, 0x36) : QColor(0xC6, 0xC8, 0xCA);  // `frame` of section 9.2
}

QString licenseText(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};  // an installation without its license shows an empty field
    QString text = QString::fromUtf8(file.readAll());
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    while (text.startsWith(u'\n'))  // only the empty lines at the start and the end: a title keeps its spaces
        text.remove(0, 1);
    while (text.endsWith(u'\n'))
        text.chop(1);
    return text;
}

// The license field: a 1 px border with the colour and the rounded corners of a group frame, the `base` colour inside,
// 12 px between the border and the text.
class LicenseField : public QFrame
{
public:
    using QFrame::QFrame;

    qreal radius = 4.0;

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(frameColour(palette()), fieldBorder));
        painter.setBrush(palette().color(QPalette::Base));
        const QRectF line = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);  // the line on whole pixels
        painter.drawRoundedRect(line, radius, radius);
    }
};

// The license text: read-only; Up and Down scroll a line, Page Up and Page Down a page, Home and End go to the start
// and the end.
class LicenseText : public QPlainTextEdit
{
public:
    using QPlainTextEdit::QPlainTextEdit;

protected:
    void keyPressEvent(QKeyEvent* event) override
    {
        const auto modifiers = event->modifiers() & ~Qt::KeypadModifier;
        if (modifiers != Qt::NoModifier) {
            QPlainTextEdit::keyPressEvent(event);
            return;
        }
        QScrollBar* bar = verticalScrollBar();
        switch (event->key()) {
        case Qt::Key_Up: bar->triggerAction(QAbstractSlider::SliderSingleStepSub); return;
        case Qt::Key_Down: bar->triggerAction(QAbstractSlider::SliderSingleStepAdd); return;
        case Qt::Key_PageUp: bar->triggerAction(QAbstractSlider::SliderPageStepSub); return;
        case Qt::Key_PageDown: bar->triggerAction(QAbstractSlider::SliderPageStepAdd); return;
        case Qt::Key_Home:
        case Qt::Key_End:
            // the cursor, not the scroll bar: the last paragraphs are laid out only when they are reached, so the
            // scroll bar's end grows on the way; moving the cursor lays them out and shows the end
            moveCursor(event->key() == Qt::Key_Home ? QTextCursor::Start : QTextCursor::End);
            ensureCursorVisible();
            return;
        default:
            QPlainTextEdit::keyPressEvent(event);
        }
    }
};

QWidget* spacer(QWidget* parent)
{
    auto* widget = new QWidget(parent);
    widget->setAttribute(Qt::WA_TransparentForMouseEvents);
    return widget;
}

}  // namespace

CAboutBox::CAboutBox(const Program& program, QWidget* parent)
    : QDialog(parent)
    , m_program(program)
{
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowSystemMenuHint | Qt::WindowMinMaxButtonsHint
                   | Qt::WindowCloseButtonHint);
    setSizeGripEnabled(false);
    const bool hasRepository = !m_program.repositoryUrl.isEmpty();

    auto* grid = new QGridLayout(this);
    grid->setHorizontalSpacing(0);
    grid->setVerticalSpacing(0);

    // The icon and the three text lines: line 1 at the top of the icon, line 3 at its bottom, line 2 halfway.
    m_icon = new QLabel(this);
    m_icon->setAlignment(Qt::AlignCenter);
    m_nameLine = new QLabel(this);
    m_nameLine->setTextFormat(Qt::PlainText);
    m_copyrightLine = new QLabel(QStringLiteral("Copyright © %1 Rob Vandenberg").arg(m_program.firstReleaseYear), this);
    m_copyrightLine->setTextFormat(Qt::PlainText);
    m_linkLine = new QLabel(this);
    m_linkLine->setTextFormat(Qt::RichText);
    m_linkLine->setOpenExternalLinks(true);
    m_linkLine->setText(QStringLiteral("<a href=\"%1\">%1</a>").arg(m_program.repositoryUrl.toHtmlEscaped()));
    m_lines = new QWidget(this);
    auto* lines = new QVBoxLayout(m_lines);
    lines->setContentsMargins(0, 0, 0, 0);
    lines->setSpacing(0);
    lines->addWidget(m_nameLine);
    if (hasRepository) {
        lines->addStretch(1);
        lines->addWidget(m_copyrightLine);
        lines->addStretch(1);
        lines->addWidget(m_linkLine);
    } else {  // the second line aligns with the bottom of the icon
        lines->addStretch(1);
        lines->addWidget(m_copyrightLine);
        m_linkLine->hide();
    }
    auto* top = new QHBoxLayout;
    top->setContentsMargins(0, 0, 0, 0);
    top->setSpacing(0);
    top->addWidget(m_icon);
    m_iconGap = spacer(this);
    top->addWidget(m_iconGap);
    top->addWidget(m_lines, 1);
    grid->addLayout(top, 0, 0, 1, 3);
    m_belowIcon = spacer(this);
    grid->addWidget(m_belowIcon, 1, 0);

    // The license field, and its scroll bar beside it, outside its border.
    m_text = new LicenseText(this);
    m_text->setReadOnly(true);
    m_text->setFrameShape(QFrame::NoFrame);
    m_text->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_text->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    m_text->document()->setDocumentMargin(0);
    m_text->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_text->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_text->setPlainText(licenseText(m_program.licenseFile));
    m_field = new LicenseField(this);
    auto* inField = new QVBoxLayout(m_field);
    inField->setSpacing(0);
    inField->addWidget(m_text);
    m_field->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    grid->addWidget(m_field, 2, 0);
    m_barGap = spacer(this);
    grid->addWidget(m_barGap, 2, 1);
    m_bar = new QScrollBar(Qt::Vertical, this);  // always shown
    m_bar->setFocusPolicy(Qt::NoFocus);
    grid->addWidget(m_bar, 2, 2);
    QScrollBar* inner = m_text->verticalScrollBar();
    connect(inner, &QScrollBar::rangeChanged, this, &CAboutBox::followRange);
    connect(inner, &QScrollBar::valueChanged, m_bar, &QScrollBar::setValue);
    connect(m_bar, &QScrollBar::valueChanged, inner, &QScrollBar::setValue);
    m_aboveButtons = spacer(this);
    grid->addWidget(m_aboveButtons, 3, 0);

    // Check for Update in the bottom left with its answer beside it, Close in the bottom right.
    m_checkButton = new QPushButton(this);
    m_checkButton->setAutoDefault(false);
    m_answerGap = spacer(this);
    m_answer = new QLabel(this);
    m_answer->setTextFormat(Qt::PlainText);
    m_answer->setWordWrap(true);
    m_closeButton = new QPushButton(this);
    m_closeButton->setAutoDefault(false);
    m_closeButton->setDefault(true);
    auto* buttons = new QHBoxLayout;
    buttons->setContentsMargins(0, 0, 0, 0);
    buttons->setSpacing(0);
    buttons->addWidget(m_checkButton);
    buttons->addWidget(m_answerGap);
    buttons->addWidget(m_answer);
    buttons->addStretch(1);
    buttons->addWidget(m_closeButton);
    grid->addLayout(buttons, 4, 0, 1, 3);
    if (!hasRepository) {
        m_checkButton->hide();
        m_answerGap->hide();
        m_answer->hide();
    }
    grid->setRowStretch(2, 1);
    grid->setColumnStretch(0, 1);

    connect(m_checkButton, &QPushButton::clicked, this, &CAboutBox::checkForUpdateRequested);
    connect(m_closeButton, &QPushButton::clicked, this, &CAboutBox::reject);

    retranslate();
    rescale();
    resize(minimumSize());
    m_text->setFocus();
}

void CAboutBox::setScaling(std::function<int(int)> scaled)
{
    scaling() = std::move(scaled);
}

void CAboutBox::setFrameColour(std::function<QColor()> colour)
{
    frameColourFunction() = std::move(colour);
}

void CAboutBox::setFrameRadius(qreal pixelsAtFullSize)
{
    frameRadius() = pixelsAtFullSize;
}

int CAboutBox::scaled(int pixelsAtFullSize)
{
    return scaling() ? scaling()(pixelsAtFullSize) : pixelsAtFullSize;
}

void CAboutBox::setUpdateAnswer(const QString& text)
{
    m_answer->setText(text);
}

void CAboutBox::rescale()
{
    const qreal factor = scaled(1000) / 1000.0;
    QFont plain = QApplication::font();
    plain.setPointSizeF(points * factor);
    setFont(plain);
    QFont first = plain;
    first.setPointSizeF(points * firstLineTimes * factor);
    first.setBold(true);
    m_nameLine->setFont(first);

    const int icon = scaled(iconSize);
    m_icon->setFixedSize(icon, icon);
    m_icon->setPixmap(m_program.icon.pixmap(QSize(icon, icon), devicePixelRatioF()));
    m_lines->setFixedHeight(icon);
    m_iconGap->setFixedSize(scaled(iconGap), 1);
    m_belowIcon->setFixedSize(1, scaled(iconGap));
    layout()->setContentsMargins(scaled(margin), scaled(margin), scaled(margin), scaled(margin));

    const int inside = fieldBorder + scaled(fieldPadding);
    m_field->layout()->setContentsMargins(inside, inside, inside, inside);
    m_field->setMinimumSize(scaled(fieldWidth), scaled(fieldHeight));
    static_cast<LicenseField*>(m_field)->radius = frameRadius() * factor;
    m_barGap->setFixedSize(scaled(barGap), 1);
    m_bar->setFixedWidth(scaled(barWidth));
    m_aboveButtons->setFixedSize(1, scaled(aboveButtons));
    m_checkButton->setFixedSize(scaled(checkWidth), scaled(buttonHeight));
    m_answerGap->setFixedSize(scaled(answerGap), 1);
    m_answer->setFixedWidth(scaled(answerWidth));
    m_closeButton->setFixedSize(scaled(closeWidth), scaled(buttonHeight));

    setMinimumSize(scaled(contentWidth), scaled(contentHeight));
    m_field->update();
}

void CAboutBox::retranslate()
{
    setWindowTitle(tr("About %1").arg(m_program.displayName));
    m_nameLine->setText(QStringLiteral("%1 %2").arg(m_program.displayName, m_program.version));
    m_checkButton->setText(tr("Check for Update"));
    m_closeButton->setText(tr("Close"));
}

void CAboutBox::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange)
        retranslate();
    QDialog::changeEvent(event);
}

void CAboutBox::showEvent(QShowEvent* event)
{
    QDialog::showEvent(event);
    m_text->setFocus();  // the license text has the keyboard focus
}

void CAboutBox::followRange(int least, int most)
{
    const QScrollBar* inner = m_text->verticalScrollBar();
    m_bar->setRange(least, most);
    m_bar->setPageStep(inner->pageStep());
    m_bar->setSingleStep(inner->singleStep());
    m_bar->setValue(inner->value());
}
