// SPDX-License-Identifier: AGPL-3.0-only
//
// CMessageBox, the message box of every Chrono program.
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

#include "c_message_box.h"

#include <QAccessible>
#include <QApplication>
#include <QCheckBox>
#include <QDebug>
#include <QClipboard>
#include <QFrame>
#include <QCloseEvent>
#include <QFontMetrics>
#include <QGridLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QScreen>
#include <QSignalBlocker>
#include <QSpacerItem>
#include <QStyle>
#include <QStyleOptionButton>
#include <QVBoxLayout>
#include <QTextEdit>

#include <algorithm>
#include <cstring>
#include <utility>

// --- Version ------------------------------------------------------------
// c_message_box.cpp 1.0.3

// --- Version history ----------------------------------------------------
// v1.0.3: QMessageBox's gaps at the nearest multiple of 6: 18 between the icon and the text, 24 left of the text
//         without an icon, 12 around the informative text; 24 above the buttons measured from the lowest text
// v1.0.2: Every gap by the Chrono spacing standard, a multiple of 6 (1.0.1 copied QMessageBox's 19, 21 and 13):
//         12 between the icon and the text, the text at the edge without an icon, 6 between the texts and the check
//         box; no reference to one program
// v1.0.1: Checked against QMessageBox side by side: setTextWidth as agreed; a button of one's own gives its place and
//         2; accepted and rejected by the button's role; the first accepting button the default of a static call;
//         the text 33 pixels in without an icon; the informative text wraps without widening the box; the detailed
//         text under a line, Show Details one width; about with the program's icon or none; a button without text
//         its role's; the interaction flags on the text only; laid out as QMessageBox, 24 pixels above the
//         buttons measured from the lowest part
// v1.0.0: Initial release: a drop-in replacement for QMessageBox that scales with the program

namespace {

// Sizes at 100%, scaled with the program. Every gap is QMessageBox's at the nearest multiple of 6, the Chrono
// spacing standard.
constexpr int edge = 12;              // between the box's edge and its contents, on all four sides (Qt 12)
constexpr int besideIcon = 18;        // between the icon and the text (Qt 19)
constexpr int withoutIcon = 24;       // left of the text in a box without an icon, inside the edge (Qt 21)
constexpr int betweenRows = 6;        // between the rows; between the buttons and the detailed text (Qt 6)
constexpr int aroundInformative = 6;  // with the spacing 12 above and below the informative text (Qt 13)
constexpr int aboveButtons = 24;      // between the lowest of the contents and the buttons
constexpr int iconSize = 48;          // the icon of a kind of box
constexpr int detailsHeight = 100; // the detailed text, while it is shown
constexpr int beyondTitle = 50;    // a box is at least as wide as its title and this much, as QMessageBox
constexpr int aboutIconSize = 64;  // the program's own icon in about()
constexpr double largestPartOfScreen = 0.9;

std::function<int(int)>& scaling()
{
    static std::function<int(int)> function;
    return function;
}

std::function<QIcon(CMessageBox::Icon)>& icons()
{
    static std::function<QIcon(CMessageBox::Icon)> function;
    return function;
}

QString showDetailsText()
{
    return QCoreApplication::translate("QMessageBox", "Show Details...");
}

QString hideDetailsText()
{
    return QCoreApplication::translate("QMessageBox", "Hide Details...");
}

// Show Details... and Hide Details... in one width, as QMessageBox's, so the buttons never move as it is clicked.
class DetailsButton : public QPushButton
{
public:
    explicit DetailsButton(QWidget* parent = nullptr)
        : QPushButton(showDetailsText(), parent)
    {
        setAutoDefault(false);
    }

    QSize sizeHint() const override
    {
        ensurePolished();
        QStyleOptionButton option;
        initStyleOption(&option);
        QSize largest;
        for (const QString& label : {showDetailsText(), hideDetailsText()}) {
            option.text = label;
            const QSize textSize = fontMetrics().size(Qt::TextShowMnemonic, label);
            largest = largest.expandedTo(style()->sizeFromContents(QStyle::CT_PushButton, &option, textSize, this));
        }
        return largest;
    }
};

// The standard button whose words a button without words gets, by its role, as QMessageBox gives them.
QDialogButtonBox::StandardButton standardButtonForRole(CMessageBox::ButtonRole role)
{
    switch (role) {
    case CMessageBox::AcceptRole:
        return QDialogButtonBox::Ok;
    case CMessageBox::RejectRole:
        return QDialogButtonBox::Cancel;
    case CMessageBox::DestructiveRole:
        return QDialogButtonBox::Discard;
    case CMessageBox::HelpRole:
        return QDialogButtonBox::Help;
    case CMessageBox::ApplyRole:
        return QDialogButtonBox::Apply;
    case CMessageBox::YesRole:
        return QDialogButtonBox::Yes;
    case CMessageBox::NoRole:
        return QDialogButtonBox::No;
    case CMessageBox::ResetRole:
        return QDialogButtonBox::Reset;
    default:
        return QDialogButtonBox::NoButton;
    }
}

} // namespace

void CMessageBox::setScaling(std::function<int(int)> scaled)
{
    scaling() = std::move(scaled);
}

void CMessageBox::setIcons(std::function<QIcon(Icon)> given)
{
    icons() = std::move(given);
}

int CMessageBox::scaled(int pixelsAtFullSize)
{
    return scaling() ? scaling()(pixelsAtFullSize) : pixelsAtFullSize;
}

QPixmap CMessageBox::iconFor(Icon icon, qreal devicePixelRatio)
{
    if (icon == NoIcon) {
        return {};
    }
    QIcon picture = icons() ? icons()(icon) : QIcon();
    if (picture.isNull()) {
        static constexpr QStyle::StandardPixmap pictures[] = {QStyle::SP_MessageBoxInformation,
                                                               QStyle::SP_MessageBoxInformation,
                                                               QStyle::SP_MessageBoxWarning,
                                                               QStyle::SP_MessageBoxCritical,
                                                               QStyle::SP_MessageBoxQuestion};
        picture = QApplication::style()->standardIcon(pictures[icon]);
    }
    const int side = scaled(iconSize);
    return picture.pixmap(QSize(side, side), devicePixelRatio);
}

CMessageBox::CMessageBox(QWidget* parent)
    : QDialog(parent, Qt::MSWindowsFixedSizeDialogHint | Qt::WindowTitleHint | Qt::WindowSystemMenuHint
                          | Qt::WindowCloseButtonHint)
    , m_iconLabel(new QLabel(this))
    , m_text(new QLabel(this))
    , m_informative(new QLabel(this))
    , m_buttons(new QDialogButtonBox(this))
{
    setModal(true);
    // Qt's own names, so that what finds the parts of a QMessageBox finds them here too.
    m_iconLabel->setObjectName(QStringLiteral("qt_msgboxex_icon_label"));
    m_text->setObjectName(QStringLiteral("qt_msgbox_label"));
    m_informative->setObjectName(QStringLiteral("qt_msgbox_informativelabel"));
    m_buttons->setObjectName(QStringLiteral("qt_msgbox_buttonbox"));
    const auto selectable = Qt::TextInteractionFlags(
        style()->styleHint(QStyle::SH_MessageBox_TextInteractionFlags, nullptr, this));
    for (QLabel* label : {m_text, m_informative}) {
        label->setTextFormat(Qt::AutoText);
        label->setTextInteractionFlags(selectable);
        label->setOpenExternalLinks(true);
        label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    }
    m_informative->hide();
    m_iconLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_iconLabel->hide();
    m_buttons->setCenterButtons(style()->styleHint(QStyle::SH_MessageBox_CenterButtons, nullptr, this) != 0);
    connect(m_buttons, &QDialogButtonBox::clicked, this, &CMessageBox::buttonPressed);
}

CMessageBox::CMessageBox(Icon icon, const QString& title, const QString& text, StandardButtons buttons,
                         QWidget* parent, Qt::WindowFlags flags)
    : CMessageBox(parent)
{
    setWindowFlags(flags | Qt::MSWindowsFixedSizeDialogHint | Qt::WindowTitleHint | Qt::WindowSystemMenuHint
                   | Qt::WindowCloseButtonHint);
    setWindowTitle(title);
    setIcon(icon);
    setText(text);
    if (buttons != NoButton) {
        setStandardButtons(buttons);
    }
}

CMessageBox::~CMessageBox() = default;

// --- Buttons --------------------------------------------------------------

void CMessageBox::addButton(QAbstractButton* button, ButtonRole role)
{
    if (button == nullptr) {
        return;
    }
    removeButton(button);
    // As QMessageBox: a button without words gets the words of its role's standard button, or is not added.
    if (button->text().isEmpty()) {
        if (const QDialogButtonBox::StandardButton standard = standardButtonForRole(role);
            standard != QDialogButtonBox::NoButton) {
            const QDialogButtonBox wordsOf(standard);
            button->setText(wordsOf.buttons().constFirst()->text());
        }
        if (button->text().isEmpty()) {
            qWarning() << "CMessageBox: cannot add" << button << "without title";
            return;
        }
    }
    m_buttons->addButton(button, QDialogButtonBox::ButtonRole(role));
    m_customButtons.append(button);
    m_autoAddOkButton = false;
    refitWhenShown();
}

QPushButton* CMessageBox::addButton(const QString& text, ButtonRole role)
{
    auto* pushButton = new QPushButton(text);
    addButton(pushButton, role);
    return pushButton;
}

QPushButton* CMessageBox::addButton(StandardButton which)
{
    QPushButton* pushButton = m_buttons->addButton(QDialogButtonBox::StandardButton(int(which) & int(ButtonMask)));
    if (pushButton != nullptr) {
        m_autoAddOkButton = false;
        refitWhenShown();
    }
    return pushButton;
}

void CMessageBox::removeButton(QAbstractButton* button)
{
    m_customButtons.removeAll(button);
    if (m_escape == button) {
        m_escape = nullptr;
    }
    if (m_default == button) {
        m_default = nullptr;
    }
    m_buttons->removeButton(button);
    refitWhenShown();
}

QList<QAbstractButton*> CMessageBox::buttons() const
{
    return m_buttons->buttons();
}

CMessageBox::ButtonRole CMessageBox::buttonRole(QAbstractButton* button) const
{
    return ButtonRole(int(m_buttons->buttonRole(button)));
}

void CMessageBox::setStandardButtons(StandardButtons buttons)
{
    m_buttons->setStandardButtons(QDialogButtonBox::StandardButtons(int(buttons) & int(ButtonMask)));
    // The buttons that went with the old standard buttons are gone (QPointer); the ones of one's own stay.
    m_autoAddOkButton = false;
    refitWhenShown();
}

CMessageBox::StandardButtons CMessageBox::standardButtons() const
{
    return StandardButtons(int(m_buttons->standardButtons()));
}

CMessageBox::StandardButton CMessageBox::standardButton(QAbstractButton* button) const
{
    return StandardButton(int(m_buttons->standardButton(button)));
}

QAbstractButton* CMessageBox::button(StandardButton which) const
{
    return m_buttons->button(QDialogButtonBox::StandardButton(int(which) & int(ButtonMask)));
}

QPushButton* CMessageBox::defaultButton() const
{
    return m_default;
}

void CMessageBox::setDefaultButton(QPushButton* button)
{
    if (button == nullptr || !m_buttons->buttons().contains(button)) {
        return;
    }
    m_default = button;
    button->setDefault(true);
    button->setFocus();
}

void CMessageBox::setDefaultButton(StandardButton which)
{
    setDefaultButton(qobject_cast<QPushButton*>(button(which)));
}

QAbstractButton* CMessageBox::escapeButton() const
{
    return m_escape;
}

void CMessageBox::setEscapeButton(QAbstractButton* button)
{
    if (button == nullptr || m_buttons->buttons().contains(button)) {
        m_escape = button;
    }
}

void CMessageBox::setEscapeButton(StandardButton which)
{
    setEscapeButton(button(which));
}

QAbstractButton* CMessageBox::clickedButton() const
{
    return m_clicked;
}

QAbstractButton* CMessageBox::detectedEscapeButton() const
{
    // As QMessageBox finds it: the one given; else Cancel; else the only button; else, of two buttons with Show
    // Details among them, the other; else the only button that rejects; else the only button that says no.
    if (m_escape != nullptr) {
        return m_escape;
    }
    if (QAbstractButton* cancel = m_buttons->button(QDialogButtonBox::Cancel)) {
        return cancel;
    }
    const QList<QAbstractButton*> all = m_buttons->buttons();
    if (all.size() == 1) {
        return all.first();
    }
    if (all.size() == 2 && m_detailsButton != nullptr) {
        return all.first() == m_detailsButton ? all.last() : all.first();
    }
    for (const QDialogButtonBox::ButtonRole role : {QDialogButtonBox::RejectRole, QDialogButtonBox::NoRole}) {
        QAbstractButton* found = nullptr;
        int count = 0;
        for (QAbstractButton* each : all) {
            if (m_buttons->buttonRole(each) == role) {
                found = each;
                ++count;
            }
        }
        if (count == 1) {
            return found;
        }
    }
    return nullptr;
}

int CMessageBox::dialogCode(int result) const
{
    if (m_clicked != nullptr) {
        switch (buttonRole(m_clicked)) {
        case AcceptRole:
        case YesRole:
            return QDialog::Accepted;
        case RejectRole:
        case NoRole:
            return QDialog::Rejected;
        default:
            break;
        }
    }
    return result;
}

int CMessageBox::returnCode(QAbstractButton* button) const
{
    // As QMessageBox: a standard button gives its value; a button of one's own its place among them and 2, out of
    // the way of QDialog's Rejected and Accepted; a button not in the box -1.
    if (const StandardButton which = standardButton(button); which != NoButton) {
        return which;
    }
    const auto place = m_customButtons.indexOf(button);
    return place >= 0 ? int(QDialog::Accepted + place + 1) : -1;
}

void CMessageBox::buttonPressed(QAbstractButton* button)
{
    if (button == m_detailsButton) {
        toggleDetails();
        return;
    }
    m_clicked = button;
    emit buttonClicked(button);
    done(returnCode(button));
}

// --- Text and icon --------------------------------------------------------

QString CMessageBox::text() const
{
    return m_text->text();
}

void CMessageBox::setText(const QString& text)
{
    m_text->setText(text);
    refitWhenShown();
}

CMessageBox::Icon CMessageBox::icon() const
{
    return m_icon;
}

void CMessageBox::setIcon(Icon icon)
{
    m_icon = icon;
    m_customPixmap = QPixmap();
    m_iconLabel->setVisible(icon != NoIcon);
    refitWhenShown();
}

QPixmap CMessageBox::iconPixmap() const
{
    // As QMessageBox, also before the box is shown: the picture of one's own, else the icon of the kind of box.
    return m_customPixmap.isNull() ? iconFor(m_icon, devicePixelRatioF()) : m_customPixmap;
}

void CMessageBox::setIconPixmap(const QPixmap& pixmap)
{
    // A picture of one's own, drawn as it is given: QMessageBox's icon becomes none.
    m_icon = NoIcon;
    m_customPixmap = pixmap;
    m_iconLabel->setVisible(!pixmap.isNull());
    refitWhenShown();
}

Qt::TextFormat CMessageBox::textFormat() const
{
    return m_text->textFormat();
}

void CMessageBox::setTextFormat(Qt::TextFormat format)
{
    m_text->setTextFormat(format);
    m_informative->setTextFormat(format);
    refitWhenShown();
}

void CMessageBox::setTextInteractionFlags(Qt::TextInteractionFlags flags)
{
    // As QMessageBox: the text only; the informative text keeps the style's.
    m_text->setTextInteractionFlags(flags);
}

Qt::TextInteractionFlags CMessageBox::textInteractionFlags() const
{
    return m_text->textInteractionFlags();
}

void CMessageBox::setInformativeText(const QString& text)
{
    m_informative->setText(text);
    m_informative->setVisible(!text.isEmpty());
    refitWhenShown();
}

QString CMessageBox::informativeText() const
{
    return m_informative->text();
}

void CMessageBox::setDetailedText(const QString& text)
{
    if (text.isEmpty()) {
        if (m_detailsButton != nullptr) {
            m_buttons->removeButton(m_detailsButton);
            delete m_detailsButton;
        }
        if (m_details != nullptr) {
            delete m_details;
            m_details = nullptr;
            m_detailsText = nullptr;
        }
        refitWhenShown();
        return;
    }
    if (m_details == nullptr) {
        // As QMessageBox: under the buttons, a line and the text below it, hidden until Show Details is clicked.
        m_details = new QWidget(this);
        auto* rows = new QVBoxLayout(m_details);
        rows->setContentsMargins(0, 0, 0, 0);
        auto* line = new QFrame(m_details);
        line->setFrameShape(QFrame::HLine);
        line->setFrameShadow(QFrame::Sunken);
        rows->addWidget(line);
        m_detailsText = new QTextEdit(m_details);
        m_detailsText->setReadOnly(true);
        m_detailsText->setFocusPolicy(Qt::NoFocus);
        rows->addWidget(m_detailsText);
        m_details->hide();
        m_detailsButton = new DetailsButton;
        m_buttons->addButton(m_detailsButton, QDialogButtonBox::ActionRole);
    }
    m_detailsText->setPlainText(text);
    refitWhenShown();
}

QString CMessageBox::detailedText() const
{
    return m_detailsText != nullptr ? m_detailsText->toPlainText() : QString();
}

void CMessageBox::toggleDetails()
{
    if (m_details == nullptr || m_detailsButton == nullptr) {
        return;
    }
    const bool show = m_details->isHidden();
    m_details->setVisible(show);
    m_detailsButton->setText(show ? hideDetailsText() : showDetailsText());
    refitWhenShown();
}

void CMessageBox::setCheckBox(QCheckBox* checkBox)
{
    if (checkBox == m_checkBox) {
        return;
    }
    // As QMessageBox: the old one goes, deleted when it was the box's; the new one may grow to the right.
    if (m_checkBox != nullptr) {
        m_checkBox->hide();
        if (m_grid != nullptr) {
            m_grid->removeWidget(m_checkBox);
        }
        if (m_checkBox->parentWidget() == this) {
            m_checkBox->setParent(nullptr);
            m_checkBox->deleteLater();
        }
    }
    m_checkBox = checkBox;
    if (checkBox != nullptr) {
        QSizePolicy policy = checkBox->sizePolicy();
        policy.setHorizontalPolicy(QSizePolicy::MinimumExpanding);
        checkBox->setSizePolicy(policy);
        checkBox->setParent(this);
        checkBox->show();
    }
    refitWhenShown();
}

QCheckBox* CMessageBox::checkBox() const
{
    return m_checkBox;
}

void CMessageBox::setOption(Option option, bool on)
{
    m_options.setFlag(option, on);
}

bool CMessageBox::testOption(Option option) const
{
    return m_options.testFlag(option);
}

void CMessageBox::setOptions(Options options)
{
    m_options = options;
}

CMessageBox::Options CMessageBox::options() const
{
    return m_options;
}

void CMessageBox::setTextWidth(int pixelsAtFullSize)
{
    m_textWidth = std::max(1, pixelsAtFullSize);
    refitWhenShown();
}

int CMessageBox::textWidth() const
{
    return m_textWidth;
}

// --- Showing and closing --------------------------------------------------

void CMessageBox::open(QObject* receiver, const char* member)
{
    // As QMessageBox: a slot that takes the button is told which one was clicked, any other that the box closed.
    const bool takesButton = member != nullptr && std::strchr(member, '*') != nullptr;
    const char* signal = takesButton ? SIGNAL(buttonClicked(QAbstractButton*)) : SIGNAL(finished(int));
    if (receiver != nullptr && member != nullptr) {
        connect(this, signal, receiver, member);
        m_openReceiver = receiver;
        m_openSignal = signal;
        m_openMember = member;
    }
    QDialog::open();
}

int CMessageBox::exec()
{
    return QDialog::exec();
}

void CMessageBox::done(int result)
{
    // As QMessageBox: closed (and deleted when asked) as QDialog closes, then accepted or rejected by the role of
    // the button clicked, then finished with the button's code.
    QPointer<CMessageBox> guard(this);
    {
        const QSignalBlocker quiet(this);
        QDialog::done(result);
    }
    if (guard == nullptr) {
        return;
    }
    const int code = dialogCode(result);
    if (code == QDialog::Accepted) {
        emit accepted();
    } else if (code == QDialog::Rejected) {
        emit rejected();
    }
    if (guard == nullptr) {
        return;
    }
    emit finished(result);
    if (guard == nullptr) {
        return;
    }
    if (m_openReceiver != nullptr) {
        disconnect(this, m_openSignal.constData(), m_openReceiver, m_openMember.constData());
    }
    m_openReceiver = nullptr;
    m_openSignal.clear();
    m_openMember.clear();
}

void CMessageBox::showEvent(QShowEvent* event)
{
    // As QMessageBox: a box asked for no buttons gets Ok, also when it has Show Details.
    if (m_autoAddOkButton) {
        addButton(Ok);
    }
    m_clicked = nullptr;
    fit();
    QDialog::showEvent(event);
    if (m_default != nullptr) {
        m_default->setFocus();
    }
    QAccessibleEvent alert(this, QAccessible::Alert);
    QAccessible::updateAccessibility(&alert);
}

void CMessageBox::closeEvent(QCloseEvent* event)
{
    // As QMessageBox: the close button stands for the escape button; without one the box stays open.
    QAbstractButton* escape = detectedEscapeButton();
    if (escape == nullptr) {
        event->ignore();
        return;
    }
    QDialog::closeEvent(event);
    if (m_clicked == nullptr) {
        m_clicked = escape;
        setResult(returnCode(escape));
    }
}

void CMessageBox::keyPressEvent(QKeyEvent* event)
{
    if (event->matches(QKeySequence::Cancel)) {
        if (QAbstractButton* escape = detectedEscapeButton()) {
            escape->click();
        }
        return;
    }
    // As QMessageBox: Ctrl+C and Ctrl+A in the detailed text while it shows.
    if (m_details != nullptr && m_details->isVisible()) {
        if (event == QKeySequence::Copy && m_detailsText->textCursor().hasSelection()) {
            m_detailsText->copy();
            return;
        }
        if (event == QKeySequence::SelectAll) {
            m_detailsText->selectAll();
            return;
        }
    }
    if (event == QKeySequence::Copy && !m_text->hasSelectedText() && !m_informative->hasSelectedText()) {
        QApplication::clipboard()->setText(copiedText());
        return;
    }
    // As QMessageBox: a button's letter clicks it without Alt.
    if ((event->modifiers() & (Qt::AltModifier | Qt::ControlModifier | Qt::MetaModifier)) == 0) {
        const int key = event->key() & ~int(Qt::KeyboardModifierMask);
        if (key != 0) {
            for (QAbstractButton* each : m_buttons->buttons()) {
                const QKeySequence shortcut = each->shortcut();
                if (!shortcut.isEmpty() && key == shortcut[0].key()) {
                    each->animateClick();
                    return;
                }
            }
        }
    }
    QDialog::keyPressEvent(event);
}

QString CMessageBox::copiedText() const
{
    // The whole box as QMessageBox puts it on the clipboard.
    const QString separator = QStringLiteral("---------------------------\n");
    QString copied = separator + windowTitle() + QLatin1Char('\n') + separator;
    copied += m_text->text() + QLatin1Char('\n') + separator;
    if (!m_informative->text().isEmpty()) {
        copied += m_informative->text() + QLatin1Char('\n') + separator;
    }
    for (const QAbstractButton* each : m_buttons->buttons()) {
        copied += each->text() + QStringLiteral("   ");
    }
    copied += QLatin1Char('\n') + separator;
    if (m_detailsText != nullptr) {
        copied += m_detailsText->toPlainText() + QLatin1Char('\n') + separator;
    }
    return copied;
}

bool CMessageBox::event(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange && m_detailsButton != nullptr && m_details != nullptr) {
        m_detailsButton->setText(m_details->isHidden() ? showDetailsText() : hideDetailsText());
    }
    return QDialog::event(event);
}

void CMessageBox::changeEvent(QEvent* event)
{
    // As QMessageBox: another style brings its own text interaction and button placing. Another scaling comes with
    // another font: every size again.
    if (event->type() == QEvent::StyleChange) {
        const auto flags = Qt::TextInteractionFlags(
            style()->styleHint(QStyle::SH_MessageBox_TextInteractionFlags, nullptr, this));
        m_text->setTextInteractionFlags(flags);
        m_informative->setTextInteractionFlags(flags);
        m_buttons->setCenterButtons(style()->styleHint(QStyle::SH_MessageBox_CenterButtons, nullptr, this) != 0);
    }
    if (event->type() == QEvent::StyleChange || event->type() == QEvent::FontChange
        || event->type() == QEvent::ApplicationFontChange) {
        refitWhenShown();
    }
    QDialog::changeEvent(event);
}

// --- Size -----------------------------------------------------------------

void CMessageBox::refitWhenShown()
{
    if (isVisible()) {
        fit();
    }
}

void CMessageBox::layOut()
{
    // The icon left over two rows and the text beside it, below the text the informative text and the check box; then
    // the buttons and the detailed text over the full width; every gap by the spacing standard.
    if (!m_customPixmap.isNull()) {
        m_iconLabel->setPixmap(m_customPixmap);
    } else if (m_icon != NoIcon) {
        m_iconLabel->setPixmap(iconFor(m_icon, devicePixelRatioF()));
    } else {
        m_iconLabel->setPixmap(QPixmap());
    }
    const bool hasIcon = !m_iconLabel->pixmap().isNull();
    const bool hasInformative = !m_informative->text().isEmpty();
    delete m_grid;
    m_grid = new QGridLayout(this);
    const int margin = scaled(edge);
    m_grid->setContentsMargins(margin, margin, margin, margin);
    m_grid->setHorizontalSpacing(0);
    m_grid->setVerticalSpacing(scaled(betweenRows));
    // The box sets its own size, from its contents and the program's scaling (fit).
    m_grid->setSizeConstraint(QLayout::SetNoConstraint);
    if (hasIcon) {
        m_grid->addWidget(m_iconLabel, 0, 0, 2, 1, Qt::AlignTop);
    }
    m_iconLabel->setVisible(hasIcon);
    // The room left of the text: beside the icon, or inside the edge without one.
    m_grid->addItem(new QSpacerItem(scaled(hasIcon ? besideIcon : withoutIcon), 0, QSizePolicy::Fixed,
                                    QSizePolicy::Fixed),
                    0, hasIcon ? 1 : 0);
    const int textColumn = hasIcon ? 2 : 1;
    m_grid->addWidget(m_text, 0, textColumn);
    int row = 1;
    if (hasInformative) {
        const int around = scaled(aroundInformative);
        m_informative->setContentsMargins(0, around, 0, around);
        m_grid->addWidget(m_informative, row++, textColumn);
    }
    m_informative->setVisible(hasInformative);
    if (m_checkBox != nullptr) {
        m_grid->addWidget(m_checkBox, row++, textColumn, 1, 1, Qt::AlignLeft);
    }
    m_grid->addWidget(m_buttons, hasIcon ? std::max(row, 2) : row, 0, 1, m_grid->columnCount());
    if (m_details != nullptr) {
        m_details->layout()->setSpacing(scaled(betweenRows));
        m_detailsText->setFixedHeight(scaled(detailsHeight));
        m_grid->addWidget(m_details, m_grid->rowCount(), 0, 1, m_grid->columnCount());
    }
}

void CMessageBox::fit()
{
    layOut();
    m_buttons->setContentsMargins(0, 0, 0, 0);

    // Wrapped as QMessageBox wraps, at the program's scaling: the text on one line while the box stays within the
    // text width, else wrapped and the box that wide; the informative text always wrapped, never widening the box
    // beyond its longest word. Never wider than 90% of the screen.
    const QScreen* shownOn = screen();
    const int screenWidth = shownOn != nullptr ? shownOn->availableGeometry().width() : scaled(m_textWidth);
    const int largest = std::max(1, int(screenWidth * largestPartOfScreen));
    const int softLimit = std::min(scaled(m_textWidth), largest);
    const bool informative = !m_informative->text().isEmpty();
    m_informative->setWordWrap(true);
    m_text->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    if (informative) {
        m_informative->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    }
    m_text->setWordWrap(false);
    int width = layoutMinimumWidth();
    if (informative) {
        m_informative->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    }
    if (width > softLimit) {
        m_text->setWordWrap(true);
        width = std::min(std::max(softLimit, layoutMinimumWidth()), largest);
    }
    if (informative) {
        m_text->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
        QSizePolicy policy(QSizePolicy::Minimum, QSizePolicy::Preferred);
        policy.setHeightForWidth(true);
        m_informative->setSizePolicy(policy);
        width = std::min(std::max(width, layoutMinimumWidth()), largest);
        policy.setHeightForWidth(m_text->wordWrap());
        m_text->setSizePolicy(policy);
    }
    // At least as wide as the title, as QMessageBox is.
    const QFontMetrics titleFont(QApplication::font("QMdiSubWindowTitleBar"));
    width = std::max(width, std::min(titleFont.horizontalAdvance(windowTitle()) + scaled(beyondTitle), largest));
    placeAt(width);

    // The spacing standard: 24 pixels between the lowest of the contents and the buttons, measured, whichever part is
    // lowest; a text's own margin below it counts as room.
    int lowest = -1;
    for (const QWidget* part : {static_cast<QWidget*>(m_iconLabel), static_cast<QWidget*>(m_text),
                                static_cast<QWidget*>(m_informative), static_cast<QWidget*>(m_checkBox.data())}) {
        if (part != nullptr && part->isVisibleTo(this) && part->geometry().bottom() < m_buttons->geometry().top()) {
            lowest = std::max(lowest, part->geometry().bottom() - part->contentsMargins().bottom());
        }
    }
    if (lowest >= 0) {
        const int gap = m_buttons->geometry().top() - lowest - 1;
        m_buttons->setContentsMargins(0, std::max(0, scaled(aboveButtons) - gap), 0, 0);
        placeAt(width);
    }
}

void CMessageBox::placeAt(int width)
{
    m_grid->invalidate();
    m_grid->activate();
    const int height = m_grid->hasHeightForWidth() ? m_grid->totalHeightForWidth(width)
                                                   : m_grid->totalMinimumSize().height();
    setFixedSize(width, height);
    m_grid->setGeometry(rect());
}

int CMessageBox::layoutMinimumWidth()
{
    m_grid->invalidate();
    m_grid->activate();
    return m_grid->totalMinimumSize().width();
}

// --- Static calls ---------------------------------------------------------

CMessageBox::StandardButton CMessageBox::ask(Icon icon, QWidget* parent, const QString& title, const QString& text,
                                             StandardButtons buttons, StandardButton defaultButton)
{
    CMessageBox box(icon, title, text, NoButton, parent);
    // As QMessageBox: each standard button in the order of their values; the default the one given, or without one
    // the first that accepts.
    for (uint mask = FirstButton; mask <= uint(LastButton); mask <<= 1) {
        if ((uint(int(buttons)) & mask) == 0) {
            continue;
        }
        QPushButton* added = box.addButton(StandardButton(mask));
        if (box.defaultButton() != nullptr) {
            continue;
        }
        if ((defaultButton == NoButton && box.buttonRole(added) == AcceptRole)
            || (defaultButton != NoButton && mask == uint(defaultButton))) {
            box.setDefaultButton(added);
        }
    }
    if (box.exec() == -1) {
        return Cancel;
    }
    return box.clickedButton() != nullptr ? box.standardButton(box.clickedButton()) : NoButton;
}

CMessageBox::StandardButton CMessageBox::information(QWidget* parent, const QString& title, const QString& text,
                                                     StandardButtons buttons, StandardButton defaultButton)
{
    return ask(Information, parent, title, text, buttons, defaultButton);
}

CMessageBox::StandardButton CMessageBox::question(QWidget* parent, const QString& title, const QString& text,
                                                  StandardButtons buttons, StandardButton defaultButton)
{
    return ask(Question, parent, title, text, buttons, defaultButton);
}

CMessageBox::StandardButton CMessageBox::warning(QWidget* parent, const QString& title, const QString& text,
                                                 StandardButtons buttons, StandardButton defaultButton)
{
    return ask(Warning, parent, title, text, buttons, defaultButton);
}

CMessageBox::StandardButton CMessageBox::critical(QWidget* parent, const QString& title, const QString& text,
                                                  StandardButtons buttons, StandardButton defaultButton)
{
    return ask(Critical, parent, title, text, buttons, defaultButton);
}

void CMessageBox::about(QWidget* parent, const QString& title, const QString& text)
{
    // As QMessageBox: the program's own icon, at most 64 pixels at 100%, or none; and Ok.
    CMessageBox box(Information, title, text, NoButton, parent);
    const QIcon programIcon = box.windowIcon();
    const int side = scaled(aboutIconSize);
    box.setIconPixmap(programIcon.pixmap(programIcon.actualSize(QSize(side, side)), box.devicePixelRatioF()));
    box.exec();
}

void CMessageBox::aboutQt(QWidget* parent, const QString& title)
{
    // Qt's own box about Qt, as a CMessageBox: Qt's own words, so that Qt's translations of them hold, and Qt's logo.
    const QString caption =
        QCoreApplication::translate("QMessageBox", "<h3>About Qt</h3><p>This program uses Qt version %1.</p>")
            .arg(QLatin1String(qVersion()));
    const QString about = QCoreApplication::translate(
        "QMessageBox",
        "<p>Qt is a C++ toolkit for cross-platform application development.</p>"
        "<p>Qt provides single-source portability across all major desktop operating systems. It is also available "
        "for embedded Linux and other embedded and mobile operating systems.</p>"
        "<p>Qt is available under multiple licensing options designed to accommodate the needs of our various "
        "users.</p>"
        "<p>Qt licensed under our commercial license agreement is appropriate for development of "
        "proprietary/commercial software where you do not want to share any source code with third parties or "
        "otherwise cannot comply with the terms of GNU (L)GPL.</p>"
        "<p>Qt licensed under GNU (L)GPL is appropriate for the development of Qt&nbsp;applications provided you can "
        "comply with the terms and conditions of the respective licenses.</p>"
        "<p>Please see <a href=\"https://%2/\">%2</a> for an overview of Qt licensing.</p>"
        "<p>Copyright (C) The Qt Company Ltd. and other contributors.</p>"
        "<p>Qt and the Qt logo are trademarks of The Qt Company Ltd.</p>"
        "<p>Qt is The Qt Company Ltd. product developed as an open source project. See "
        "<a href=\"https://%3/\">%3</a> for more information.</p>")
                              .arg(QStringLiteral("qt.io/licensing"), QStringLiteral("qt.io"));
    CMessageBox box(parent);
    box.setWindowTitle(title.isEmpty() ? QCoreApplication::translate("QMessageBox", "About Qt") : title);
    box.setText(caption);
    box.setInformativeText(about);
    const QIcon logo(QStringLiteral(":/qt-project.org/qmessagebox/images/qtlogo-64.png"));
    const int side = scaled(aboutIconSize);
    if (!logo.isNull()) {
        box.setIconPixmap(logo.pixmap(QSize(side, side), box.devicePixelRatioF()));
    }
    box.exec();
}

QPixmap CMessageBox::standardIcon(Icon icon)
{
    return iconFor(icon, qApp != nullptr ? qApp->devicePixelRatio() : 1.0);
}
