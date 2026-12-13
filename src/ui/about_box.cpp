#include "about_box.h"

#include "window_place.h"
#include "core/release_check.h"
#include "core/version.h"
#include "fixed_dialog.h"
#include "language_switch.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "settings/theme.h"
#include "updater.h"

#include <algorithm>

#include <QApplication>
#include <QEvent>
#include <QFile>
#include <QHBoxLayout>
#include <QIcon>
#include <QImage>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSettings>
#include <QStyleOptionSlider>
#include <QTextDocument>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// about_box.cpp 2.0.50

// --- Version history ----------------------------------------------------
// v2.0.50: The scroll bar's parts come 2 pixels in from the style; the handle keeps its place in the border
// v1.0.42: Its size kept at 100% and its place, by WindowPlace (2.3); the pixel geometry dropped
// v1.0.34: Copied from Chrono IP Scanner 1.5.131 for Chrono Disk Map
// v1.5.131: Colours by name from the theme file; licence field 580 x 286; answer 320 px; Check for Update; Page Up
//           and Page Down scroll one page (changelist CO)
// v1.4.128: The faded button text's alpha a float, as Qt asks (the Windows build stopped on it)
// v1.4.127: The measures, font, colours and scroll bar of APPLICATION-REQUIREMENTS.md section 6; only the licence
//           file's own text (changelist CM)
// v1.4.126: The lines 16 pixels after the icon, their last visible row 16 pixels above the licence text (the owner)
// v1.4.125: 13 pixels between the icon and the licence text, as in Chrono Vault (changelist CK)
// v1.4.124: The name, the copyright and the link together exactly as high as the icon (changelist CJ)
// v1.3.111: Its texts follow a change of language while it is open (changelist BW)
// v1.1.66: The spacing standard; the licence text flows in paragraphs
// v0.0.29: Check for update uses the update of Part A section 11; its answers shown in the box
// v0.0.22: Centred on the main window the first time
// v0.0.12: Initial release

namespace chrono_disk_map {

namespace {

const QString geometryKey = QStringLiteral("about/geometry");

QIcon programIcon()
{
    return QIcon(QStringLiteral(":/chrono-disk-map.svg"));
}

// The measures of APPLICATION-REQUIREMENTS.md section 6.1, in pixels at 100%.
constexpr int outerMargin = 18;
constexpr int iconSize = 80;
constexpr int besideIcon = 18;
constexpr int belowIcon = 18;
constexpr int fieldWidth = 580;
constexpr int fieldHeight = 286;
constexpr int fieldBorder = 1;
constexpr int fieldPadding = 12;
constexpr int beforeScrollBar = 6;
constexpr int scrollBarWidth = 18;
constexpr int aboveButtons = 24;
constexpr int buttonHeight = 36;
constexpr int checkWidth = 150;
constexpr int closeWidth = 100;
constexpr int beforeAnswer = 16;
constexpr int answerWidth = 320;
constexpr int buttonRounding = 3;
// The first and smallest size of the window: the sum of the parts.
constexpr int firstWidth = outerMargin + fieldWidth + beforeScrollBar + scrollBarWidth + outerMargin;
constexpr int firstHeight = outerMargin + iconSize + belowIcon + fieldHeight + aboveButtons + buttonHeight + outerMargin;
// Its font, in points at 100%; the name is bold and 1.4 times as large.
constexpr double fontPoints = 11.0;
constexpr double nameFactor = 1.4;

// The colours of both themes (section 6, all mandatory).
struct AboutColors
{
    QRgb window;
    QRgb text;
    QRgb field;
    QRgb border;
    QRgb groove;
    QRgb handle;
    QRgb buttonTop;
    QRgb buttonBottom;
    QRgb link;
    QRgb buttonText;
    QRgb buttonOutline;
    QRgb selection;
    QRgb selectedText;
};

// By name from the theme file (application-requirements.md, section 16): window, window_text, base, field_border,
// scrollbar_groove, scrollbar_handle, button_top, button_bottom, link, button_text, button_border, highlight,
// highlighted_text.
AboutColors colorsInUse()
{
    const auto rgb = [](ThemeColour name) { return themeColour(name).rgba(); };
    return {rgb(ThemeColour::Window),       rgb(ThemeColour::WindowText),      rgb(ThemeColour::Base),
            rgb(ThemeColour::FieldBorder),  rgb(ThemeColour::ScrollbarGroove), rgb(ThemeColour::ScrollbarHandle),
            rgb(ThemeColour::ButtonTop),    rgb(ThemeColour::ButtonBottom),    rgb(ThemeColour::Link),
            rgb(ThemeColour::ButtonText),   rgb(ThemeColour::ButtonBorder),    rgb(ThemeColour::Highlight),
            rgb(ThemeColour::HighlightedText)};
}

QString hex(QRgb color)
{
    return QColor(color).name();
}

// The last row of a label's text that shows anything, from the label's top: where the eye sees its text end (the
// link's underline). Drawn as the label draws it: its text in its font, from its top, without margins.
int lastVisibleRow(const QLabel* label)
{
    QTextDocument document;
    document.setDocumentMargin(0);
    document.setDefaultFont(label->font());
    if (label->textFormat() == Qt::PlainText) {
        document.setPlainText(label->text());
    } else {
        document.setHtml(label->text());
    }
    const QSize size = document.size().toSize().expandedTo(label->sizeHint());
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        document.drawContents(&painter);
    }
    for (int row = image.height() - 1; row >= 0; --row) {
        const auto* pixels = reinterpret_cast<const QRgb*>(image.constScanLine(row));
        for (int column = 0; column < image.width(); ++column) {
            if (qAlpha(pixels[column]) != 0) {
                return row;
            }
        }
    }
    return label->sizeHint().height() - 1;
}

// The icon with the name, the copyright and the link beside it, 18 pixels after the icon (section 6.1, item 4): the
// name's top at the icon's top, the link's last visible row (its underline) on the icon's last row, the copyright
// centred between the middles of those two. The header is as high as the icon; the empty rows of the link's label
// below its underline fall outside it.
class AboutHeader : public QWidget
{
public:
    AboutHeader(QLabel* icon, QLabel* name, QLabel* copyright, QLabel* link)
        : m_icon(icon)
        , m_name(name)
        , m_copyright(copyright)
        , m_link(link)
    {
        for (QLabel* label : {icon, name, copyright, link}) {
            label->setParent(this);
        }
    }

    QSize sizeHint() const override
    {
        const int width = textLeft()
                          + std::max({m_name->sizeHint().width(), m_copyright->sizeHint().width(),
                                      m_link->sizeHint().width()});
        return {width, m_icon->sizeHint().height()};
    }

    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    bool event(QEvent* event) override
    {
        // A part that changed its size (a new scale, font or language) asks its parent to be laid out again.
        if (event->type() == QEvent::LayoutRequest) {
            updateGeometry();
            placeParts();
        }
        return QWidget::event(event);
    }

    void resizeEvent(QResizeEvent* event) override
    {
        QWidget::resizeEvent(event);
        placeParts();
    }

private:
    int textLeft() const { return m_icon->sizeHint().width() + scaledSize(besideIcon); }

    // Measured once per text and font of the link.
    int linkLastVisibleRow() const
    {
        if (m_measuredText != m_link->text() || m_measuredFont != m_link->font()) {
            m_measuredText = m_link->text();
            m_measuredFont = m_link->font();
            m_lastVisibleRow = lastVisibleRow(m_link);
        }
        return m_lastVisibleRow;
    }

    void placeParts()
    {
        const QSize icon = m_icon->sizeHint();
        const int left = textLeft();
        const int textWidth = std::max(0, width() - left);
        const int nameHeight = m_name->sizeHint().height();
        const int copyrightHeight = m_copyright->sizeHint().height();
        const int linkHeight = m_link->sizeHint().height();
        const int linkTop = icon.height() - 1 - linkLastVisibleRow();
        const double middle = (nameHeight / 2.0 + linkTop + linkHeight / 2.0) / 2.0;
        m_icon->setGeometry(0, 0, icon.width(), icon.height());
        m_name->setGeometry(left, 0, textWidth, nameHeight);
        m_copyright->setGeometry(left, qRound(middle - copyrightHeight / 2.0), textWidth, copyrightHeight);
        m_link->setGeometry(left, linkTop, textWidth, linkHeight);
    }

    QLabel* m_icon;
    QLabel* m_name;
    QLabel* m_copyright;
    QLabel* m_link;
    mutable QString m_measuredText;
    mutable QFont m_measuredFont;
    mutable int m_lastVisibleRow = 0;
};

// The scroll bar beside the licence text, outside its border (section 6.1, item 6): always shown, with arrows at both
// ends, in the colours of section 6. Where its parts are, and so what a click does, is the style's own.
class AboutScrollBar : public QScrollBar
{
public:
    AboutScrollBar()
        : QScrollBar(Qt::Vertical)
    {
    }

protected:
    void paintEvent(QPaintEvent* /*event*/) override
    {
        const AboutColors colors = colorsInUse();
        QStyleOptionSlider option;
        initStyleOption(&option);
        const QRect up = style()->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarSubLine, this);
        const QRect down = style()->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarAddLine, this);
        const QRect handle = style()->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarSlider, this);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const int border = scaledSize(fieldBorder);
        painter.fillRect(rect(), QColor(colors.border));
        painter.fillRect(rect().adjusted(border, border, -border, -border), QColor(colors.groove));
        // The handle stands inside the border with a little room on each side; nothing to scroll leaves no handle.
        // The style already places the parts 2 pixels in from the edges, which is that little room.
        if (maximum() > minimum()) {
            const int room = border;
            const QRectF shown = QRectF(handle).adjusted(room, scaledSize(1), -room, -scaledSize(1));
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(colors.handle));
            painter.drawRoundedRect(shown, shown.width() / 3.0, shown.width() / 3.0);
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(isEnabled() && maximum() > minimum() ? QColor(colors.handle) : QColor(colors.border));
        const auto arrow = [&painter](const QRect& area, bool pointsUp) {
            const QPointF centre = QRectF(area).center();
            const double half = area.width() / 4.0;
            const double tip = pointsUp ? -half / 2.0 : half / 2.0;
            QPainterPath path;
            path.moveTo(centre.x() - half, centre.y() - tip);
            path.lineTo(centre.x() + half, centre.y() - tip);
            path.lineTo(centre.x(), centre.y() + tip);
            path.closeSubpath();
            painter.drawPath(path);
        };
        arrow(up, true);
        arrow(down, false);
    }
};

} // namespace

AboutBox::AboutBox(QSettings& settings, Updater& updater, QWidget* parent)
    : QDialog(parent)
    , m_settings(settings)
    , m_updater(updater)
    , m_licence(new QPlainTextEdit)
    , m_scrollBar(new AboutScrollBar)
    , m_check(new QPushButton)
    , m_answer(new QLabel)
{
    // A window with its own frame buttons, as every resizable window.
    setWindowFlags(Qt::Window | Qt::WindowTitleHint | Qt::WindowMaximizeButtonHint | Qt::WindowCloseButtonHint);
    auto* icon = new QLabel;
    icon->setObjectName(QStringLiteral("aboutIcon"));
    auto* name = new QLabel(QStringLiteral("Chrono Disk Map %1").arg(programVersion()));
    auto* copyright = new QLabel;
    auto* link = new QLabel(QStringLiteral("<a href=\"%1\">%1</a>").arg(repositoryPage.toString()));
    link->setTextFormat(Qt::RichText);
    link->setOpenExternalLinks(true);
    name->setObjectName(QStringLiteral("aboutName"));
    copyright->setObjectName(QStringLiteral("aboutCopyright"));
    link->setObjectName(QStringLiteral("aboutLink"));
    auto* header = new AboutHeader(icon, name, copyright, link);
    // 11 points, the name bold at 1.4 times that, all scaled (section 6, item 5; 6.1, item 4).
    whenScaled(this, [this, icon, name, header] {
        QFont font = programFontAtFullSize();
        font.setPointSizeF(fontPoints);
        setFont(scaledFont(font));
        font.setBold(true);
        font.setPointSizeF(fontPoints * nameFactor);
        name->setFont(scaledFont(font));
        icon->setPixmap(programIcon().pixmap(scaledSize(iconSize), scaledSize(iconSize)));
        header->updateGeometry();
        showColors();
    });

    // Only the licence file's own text, which has no hard wraps inside its sentences (section 6).
    m_licence->setObjectName(QStringLiteral("aboutLicence"));
    m_licence->setReadOnly(true);
    m_licence->setPlainText(licenceText());
    m_licence->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_licence->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setScaledMinimumWidth(m_licence, fieldWidth);
    setScaledMinimumHeight(m_licence, fieldHeight);
    // The scroll bar beside it scrolls it and follows it: the text box's own scroll bar, hidden, holds the place.
    m_scrollBar->setObjectName(QStringLiteral("aboutScrollBar"));
    setScaledFixedWidth(m_scrollBar, scrollBarWidth);
    QScrollBar* inner = m_licence->verticalScrollBar();
    const auto follow = [this, inner] {
        m_scrollBar->setRange(inner->minimum(), inner->maximum());
        m_scrollBar->setPageStep(inner->pageStep());
        m_scrollBar->setSingleStep(inner->singleStep());
        m_scrollBar->setValue(inner->value());
    };
    connect(inner, &QScrollBar::rangeChanged, this, follow);
    connect(inner, &QScrollBar::valueChanged, m_scrollBar, &QScrollBar::setValue);
    connect(m_scrollBar, &QScrollBar::valueChanged, inner, &QScrollBar::setValue);
    m_licence->installEventFilter(this);
    qApp->installEventFilter(this);
    follow();

    auto* close = new QPushButton;
    close->setObjectName(QStringLiteral("aboutClose"));
    m_check->setObjectName(QStringLiteral("aboutCheck"));
    setScaledFixedSize(m_check, QSize(checkWidth, buttonHeight));
    setScaledFixedSize(close, QSize(closeWidth, buttonHeight));
    m_check->setAutoDefault(false);
    close->setDefault(true);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    // It always checks, even when Settings > General says Never (Part A 11.2).
    connect(m_check, &QPushButton::clicked, &m_updater, &Updater::checkNow);
    connect(&m_updater, &Updater::stateChanged, this, &AboutBox::showAnswer);
    m_answer->setObjectName(QStringLiteral("aboutAnswer"));
    m_answer->setTextFormat(Qt::PlainText);
    m_answer->setWordWrap(true);
    setScaledFixedWidth(m_answer, answerWidth);
    // In the language in use, also after a change while it is open (Part A section 5.1).
    showTranslated(this, [this, copyright, close] {
        setWindowTitle(tr("About Chrono Disk Map"));
        copyright->setText(tr("Copyright © 2026 Rob Vandenberg"));
        m_check->setText(tr("Check for Update"));
        close->setText(tr("Close"));
        showAnswer();
    });

    // Section 6.1: 18 around, the icon, 18, the licence field with 6 to its scroll bar, 24, the buttons.
    auto* field = new QHBoxLayout;
    field->addWidget(m_licence, 1);
    setScaledSpacing(field, beforeScrollBar);
    field->addWidget(m_scrollBar);
    auto* buttons = new QHBoxLayout;
    buttons->setSpacing(0);
    buttons->addWidget(m_check);
    addScaledSpacing(buttons, beforeAnswer);
    buttons->addWidget(m_answer);
    buttons->addStretch(1);
    buttons->addWidget(close);
    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(0);
    setScaledMargins(layout, QMargins(outerMargin, outerMargin, outerMargin, outerMargin));
    layout->addWidget(header);
    addScaledSpacing(layout, belowIcon);
    layout->addLayout(field, 1);
    addScaledSpacing(layout, aboveButtons);
    layout->addLayout(buttons);
    setScaledWindowSize(this, QSize(firstWidth, firstHeight));
    // The licence text has the keyboard focus when the window opens (section 6.1).
    m_licence->setFocus();
    // Its size (at 100%) and place as it was left; the first time centred on the main window (2.3)
    new WindowPlace(this, QStringLiteral("about"));
}

QString AboutBox::licenceText() const
{
    // The licence file itself, as the package carries it (section 6 and 8.2): nothing added, nothing joined.
    QFile file(QStringLiteral(":/LICENSE"));
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

bool AboutBox::eventFilter(QObject* watched, QEvent* event)
{
    // A change of the theme changes the program's palette; the box, with a palette of its own, is not told itself.
    if (watched == qApp && event->type() == QEvent::ApplicationPaletteChange) {
        showColors();
    }
    // Home and End go to the start and the end of the licence text (section 6.1), not the hidden cursor; Page Up and
    // Page Down scroll exactly one page (application-requirements.md, section 16): moving the hidden cursor a page
    // scrolled one line more.
    if (watched == m_licence && event->type() == QEvent::KeyPress) {
        const auto* key = static_cast<QKeyEvent*>(event);
        if (key->modifiers() == Qt::NoModifier && (key->key() == Qt::Key_PageUp || key->key() == Qt::Key_PageDown)) {
            // Set directly: the text box turns a page action into a move of its hidden cursor by its whole height,
            // which counts the line shown in part as well.
            QScrollBar* inner = m_licence->verticalScrollBar();
            inner->setValue(inner->value() + (key->key() == Qt::Key_PageUp ? -inner->pageStep() : inner->pageStep()));
            return true;
        }
        if (key->modifiers() == Qt::NoModifier && (key->key() == Qt::Key_Home || key->key() == Qt::Key_End)) {
            QScrollBar* inner = m_licence->verticalScrollBar();
            if (key->key() == Qt::Key_Home) {
                inner->triggerAction(QAbstractSlider::SliderToMinimum);
                return true;
            }
            // The text box lays out the text below only when it gets there, which may make the end lie further on.
            for (int tries = 0; tries < 10 && inner->value() < inner->maximum(); ++tries) {
                inner->triggerAction(QAbstractSlider::SliderToMaximum);
            }
            return true;
        }
    }
    // A new size of the text box gives it a new page; the scroll bar beside it takes that over.
    if (watched == m_licence && event->type() == QEvent::Resize) {
        QMetaObject::invokeMethod(
            this,
            [this] {
                const QScrollBar* inner = m_licence->verticalScrollBar();
                m_scrollBar->setPageStep(inner->pageStep());
            },
            Qt::QueuedConnection);
    }
    return QDialog::eventFilter(watched, event);
}

void AboutBox::showColors()
{
    const AboutColors colors = colorsInUse();
    // A button that cannot be pressed (while the check runs) shows its text faded.
    QColor fadedText(colors.buttonText);
    fadedText.setAlphaF(0.45F);
    const QString buttons = QStringLiteral("QPushButton#aboutCheck, QPushButton#aboutClose");
    const QString gradient = QStringLiteral("qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 %1, stop:1 %2)");
    setStyleSheet(
        QStringLiteral("QPlainTextEdit#aboutLicence { background: %1; color: %2; border: %3px solid %4; padding: %5px;"
                       " selection-background-color: %6; selection-color: %7; }")
            .arg(hex(colors.field), hex(colors.text), QString::number(scaledSize(fieldBorder)), hex(colors.border),
                 QString::number(scaledSize(fieldPadding)), hex(colors.selection), hex(colors.selectedText))
        + QStringLiteral(" %1 { color: %2; border: %3px solid %4; border-radius: %5px; background: %6; }")
              .arg(buttons, hex(colors.buttonText), QString::number(scaledSize(fieldBorder)), hex(colors.buttonOutline),
                   QString::number(scaledSize(buttonRounding)),
                   gradient.arg(hex(colors.buttonTop), hex(colors.buttonBottom)))
        + QStringLiteral(" QPushButton#aboutCheck:pressed, QPushButton#aboutClose:pressed { background: %1; }")
              .arg(gradient.arg(hex(colors.buttonBottom), hex(colors.buttonTop)))
        + QStringLiteral(" QPushButton#aboutCheck:focus, QPushButton#aboutClose:focus { border-color: %1; }")
              .arg(hex(colors.selection))
        + QStringLiteral(" QPushButton#aboutCheck:disabled, QPushButton#aboutClose:disabled { color: %1; }")
              .arg(QStringLiteral("rgba(%1, %2, %3, %4)")
                       .arg(fadedText.red())
                       .arg(fadedText.green())
                       .arg(fadedText.blue())
                       .arg(fadedText.alpha())));
    // After the style sheet: a new style sheet puts back the palette the box had when the first one came.
    QPalette palette = this->palette();
    palette.setColor(QPalette::Window, QColor(colors.window));
    for (const QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text}) {
        palette.setColor(role, QColor(colors.text));
    }
    palette.setColor(QPalette::Base, QColor(colors.field));
    palette.setColor(QPalette::ButtonText, QColor(colors.buttonText));
    palette.setColor(QPalette::Link, QColor(colors.link));
    palette.setColor(QPalette::LinkVisited, QColor(colors.link));
    palette.setColor(QPalette::Highlight, QColor(colors.selection));
    palette.setColor(QPalette::HighlightedText, QColor(colors.selectedText));
    setPalette(palette);
    m_scrollBar->update();
}

void AboutBox::done(int result)
{
    // Its size and place are kept by WindowPlace as it hides; the pixel geometry of before 1.0.42 is dropped
    m_settings.remove(geometryKey);
    QDialog::done(result);
}

void AboutBox::showAnswer()
{
    using State = Updater::State;
    const State state = m_updater.state();
    m_check->setEnabled(state != State::Checking);
    // A found update is offered in its own box; the box shows the other answers itself (Part A 11.8).
    const bool own = state == State::Checking || state == State::Current || state == State::Unreachable
                     || state == State::NotInstalled;
    m_answer->setText(own ? m_updater.message() : QString());
}

} // namespace chrono_disk_map
