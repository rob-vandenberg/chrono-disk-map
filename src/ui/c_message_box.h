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

#pragma once

#include <QByteArray>
#include <QDialog>
#include <QDialogButtonBox>
#include <QIcon>
#include <QList>
#include <QPixmap>
#include <QPointer>
#include <QString>

#include <functional>

class QAbstractButton;
class QCheckBox;
class QGridLayout;
class QLabel;
class QPushButton;
class QTextEdit;

// --- Version ------------------------------------------------------------
// c_message_box.h 1.0.3

// --- Version history ----------------------------------------------------
// v1.0.3: QMessageBox's gaps at the nearest multiple of 6
// v1.0.2: Laid out by the Chrono spacing standard; no reference to one program
// v1.0.1: setTextWidth and defaultTextWidth as agreed (1.0.0 renamed them); exec a public slot; Button and the
//         two-button static calls, as QMessageBox; layOut, placeAt, dialogCode
// v1.0.0: Initial release: a drop-in replacement for QMessageBox that scales with the program

// The message box of every Chrono program, in place of QMessageBox; how to use it is in the CMessageBox README of the
// shared code.
//
// QMessageBox wraps its text at a fixed width whatever the font size, so it never scales with a program's UI scaling.
// CMessageBox does, up and down, and is otherwise QMessageBox: the same members, enums, values, signals and static
// calls, and the same behaviour of Esc, the close button, the default button, Ctrl+C and the detailed text. It is laid
// out by the Chrono spacing standard: QMessageBox's gaps at the nearest multiple of 6 pixels at 100%. A program
// changes from QMessageBox to CMessageBox by the name alone.
//
// These two files depend on Qt alone, stand in no namespace and are copied unchanged into every Chrono program; they
// carry their own version, the same in every copy. Each program tells CMessageBox once at start how large a size of
// 100% is at its UI scaling now, and which icons it draws (setScaling and setIcons). Without them it draws at 100% with
// the style's icons.
class CMessageBox : public QDialog
{
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText)
    Q_PROPERTY(Icon icon READ icon WRITE setIcon)
    Q_PROPERTY(QPixmap iconPixmap READ iconPixmap WRITE setIconPixmap)
    Q_PROPERTY(Qt::TextFormat textFormat READ textFormat WRITE setTextFormat)
    Q_PROPERTY(StandardButtons standardButtons READ standardButtons WRITE setStandardButtons)
    Q_PROPERTY(QString detailedText READ detailedText WRITE setDetailedText)
    Q_PROPERTY(QString informativeText READ informativeText WRITE setInformativeText)
    Q_PROPERTY(Qt::TextInteractionFlags textInteractionFlags READ textInteractionFlags WRITE setTextInteractionFlags)
    Q_PROPERTY(Options options READ options WRITE setOptions)

public:
    // The values of QMessageBox's own enums, so that a program's code means the same with either.
    enum Icon {
        NoIcon = 0,
        Information = 1,
        Warning = 2,
        Critical = 3,
        Question = 4,
    };
    Q_ENUM(Icon)

    enum ButtonRole {
        InvalidRole = QDialogButtonBox::InvalidRole,
        AcceptRole = QDialogButtonBox::AcceptRole,
        RejectRole = QDialogButtonBox::RejectRole,
        DestructiveRole = QDialogButtonBox::DestructiveRole,
        ActionRole = QDialogButtonBox::ActionRole,
        HelpRole = QDialogButtonBox::HelpRole,
        YesRole = QDialogButtonBox::YesRole,
        NoRole = QDialogButtonBox::NoRole,
        ResetRole = QDialogButtonBox::ResetRole,
        ApplyRole = QDialogButtonBox::ApplyRole,
        NRoles,
    };
    Q_ENUM(ButtonRole)

    enum StandardButton {
        NoButton = QDialogButtonBox::NoButton,
        Ok = QDialogButtonBox::Ok,
        Save = QDialogButtonBox::Save,
        SaveAll = QDialogButtonBox::SaveAll,
        Open = QDialogButtonBox::Open,
        Yes = QDialogButtonBox::Yes,
        YesToAll = QDialogButtonBox::YesToAll,
        No = QDialogButtonBox::No,
        NoToAll = QDialogButtonBox::NoToAll,
        Abort = QDialogButtonBox::Abort,
        Retry = QDialogButtonBox::Retry,
        Ignore = QDialogButtonBox::Ignore,
        Close = QDialogButtonBox::Close,
        Cancel = QDialogButtonBox::Cancel,
        Discard = QDialogButtonBox::Discard,
        Help = QDialogButtonBox::Help,
        Apply = QDialogButtonBox::Apply,
        Reset = QDialogButtonBox::Reset,
        RestoreDefaults = QDialogButtonBox::RestoreDefaults,
        FirstButton = Ok,
        LastButton = RestoreDefaults,
        YesAll = YesToAll,
        NoAll = NoToAll,
        Default = 0x00000100,
        Escape = 0x00000200,
        FlagMask = 0x00000300,
        ButtonMask = ~FlagMask,
    };
    Q_ENUM(StandardButton)
    typedef StandardButton Button;
    Q_DECLARE_FLAGS(StandardButtons, StandardButton)
    Q_FLAG(StandardButtons)

    enum class Option {
        DontUseNativeDialog = 0x00000001,
    };
    Q_ENUM(Option)
    Q_DECLARE_FLAGS(Options, Option)
    Q_FLAG(Options)

    // Each program, once at start: how large a size of 100% is at the program's UI scaling now, and the program's own
    // icon for each kind of box.
    static void setScaling(std::function<int(int)> scaled);
    static void setIcons(std::function<QIcon(Icon)> icons);

    // The width of a box whose text wraps, in pixels at 100%: QMessageBox's. A Chrono addition.
    static constexpr int defaultTextWidth = 500;

    explicit CMessageBox(QWidget* parent = nullptr);
    CMessageBox(Icon icon, const QString& title, const QString& text, StandardButtons buttons = NoButton,
                QWidget* parent = nullptr, Qt::WindowFlags flags = Qt::Dialog | Qt::MSWindowsFixedSizeDialogHint);
    ~CMessageBox() override;

    void addButton(QAbstractButton* button, ButtonRole role);
    QPushButton* addButton(const QString& text, ButtonRole role);
    QPushButton* addButton(StandardButton button);
    void removeButton(QAbstractButton* button);
    QList<QAbstractButton*> buttons() const;
    ButtonRole buttonRole(QAbstractButton* button) const;

    void setStandardButtons(StandardButtons buttons);
    StandardButtons standardButtons() const;
    StandardButton standardButton(QAbstractButton* button) const;
    QAbstractButton* button(StandardButton which) const;

    QPushButton* defaultButton() const;
    void setDefaultButton(QPushButton* button);
    void setDefaultButton(StandardButton button);
    QAbstractButton* escapeButton() const;
    void setEscapeButton(QAbstractButton* button);
    void setEscapeButton(StandardButton button);
    QAbstractButton* clickedButton() const;

    QString text() const;
    void setText(const QString& text);
    Icon icon() const;
    void setIcon(Icon icon);
    QPixmap iconPixmap() const;
    void setIconPixmap(const QPixmap& pixmap);
    Qt::TextFormat textFormat() const;
    void setTextFormat(Qt::TextFormat format);
    void setTextInteractionFlags(Qt::TextInteractionFlags flags);
    Qt::TextInteractionFlags textInteractionFlags() const;
    void setInformativeText(const QString& text);
    QString informativeText() const;
    void setDetailedText(const QString& text);
    QString detailedText() const;

    // The box takes the check box; the one before goes, deleted when the box owned it.
    void setCheckBox(QCheckBox* checkBox);
    QCheckBox* checkBox() const;

    void setOption(Option option, bool on = true);
    bool testOption(Option option) const;
    void setOptions(Options options);
    Options options() const;

    // The width of a box whose text wraps, in pixels at 100%, scaled with the program. A Chrono addition.
    void setTextWidth(int pixelsAtFullSize);
    int textWidth() const;

    using QDialog::open;
    // Opens the box window-modal: `member` is called with the button clicked when it takes a QAbstractButton*, else
    // when the box closes; disconnected again as the box closes.
    void open(QObject* receiver, const char* member);

    static StandardButton information(QWidget* parent, const QString& title, const QString& text,
                                      StandardButtons buttons = Ok, StandardButton defaultButton = NoButton);
    static StandardButton question(QWidget* parent, const QString& title, const QString& text,
                                   StandardButtons buttons = StandardButtons(Yes | No),
                                   StandardButton defaultButton = NoButton);
    static StandardButton warning(QWidget* parent, const QString& title, const QString& text,
                                  StandardButtons buttons = Ok, StandardButton defaultButton = NoButton);
    static StandardButton critical(QWidget* parent, const QString& title, const QString& text,
                                   StandardButtons buttons = Ok, StandardButton defaultButton = NoButton);
    // QMessageBox's forms with two buttons, the second the default; question, warning and critical give an int.
    static StandardButton information(QWidget* parent, const QString& title, const QString& text,
                                      StandardButton button0, StandardButton button1 = NoButton)
    {
        return information(parent, title, text, StandardButtons(button0), button1);
    }
    static int question(QWidget* parent, const QString& title, const QString& text, StandardButton button0,
                        StandardButton button1)
    {
        return question(parent, title, text, StandardButtons(button0), button1);
    }
    static int warning(QWidget* parent, const QString& title, const QString& text, StandardButton button0,
                       StandardButton button1)
    {
        return warning(parent, title, text, StandardButtons(button0), button1);
    }
    static int critical(QWidget* parent, const QString& title, const QString& text, StandardButton button0,
                        StandardButton button1)
    {
        return critical(parent, title, text, StandardButtons(button0), button1);
    }
    static void about(QWidget* parent, const QString& title, const QString& text);
    static void aboutQt(QWidget* parent, const QString& title = QString());
    // The icon of a kind of box as it is drawn now: the program's own, at the program's scaling.
    static QPixmap standardIcon(Icon icon);

signals:
    void buttonClicked(QAbstractButton* button);

public slots:
    // The standard button clicked; a button of one's own its place among them and 2 (see clickedButton).
    int exec() override;
    void done(int result) override;

protected:
    bool event(QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    static StandardButton ask(Icon icon, QWidget* parent, const QString& title, const QString& text,
                              StandardButtons buttons, StandardButton defaultButton);
    static int scaled(int pixelsAtFullSize);
    static QPixmap iconFor(Icon icon, qreal devicePixelRatio);

    void buttonPressed(QAbstractButton* button);
    // QDialog's Accepted or Rejected for the button clicked, by its role; else the result, as QDialog has it.
    int dialogCode(int result) const;
    // The width the box needs at least, with its contents as they are set now.
    int layoutMinimumWidth();
    void toggleDetails();
    // The button Esc and the close button stand for, as QMessageBox finds it.
    QAbstractButton* detectedEscapeButton() const;
    int returnCode(QAbstractButton* button) const;
    QString copiedText() const;
    // Every size from the program's scaling now; wrapped as QMessageBox wraps; the box as large as its contents.
    void fit();
    void layOut();
    // The box this wide, as high as its contents need, every part in its place.
    void placeAt(int width);
    void refitWhenShown();

    Icon m_icon = NoIcon;
    QPixmap m_customPixmap;
    int m_textWidth = defaultTextWidth;
    Options m_options;
    bool m_autoAddOkButton = true;
    QGridLayout* m_grid = nullptr;
    QLabel* m_iconLabel;
    QLabel* m_text;
    QLabel* m_informative;
    QDialogButtonBox* m_buttons;
    QList<QAbstractButton*> m_customButtons;
    QPointer<QPushButton> m_default;
    QPointer<QAbstractButton> m_escape;
    QPointer<QAbstractButton> m_clicked;
    QPointer<QCheckBox> m_checkBox;
    QPointer<QPushButton> m_detailsButton;
    QWidget* m_details = nullptr;
    QTextEdit* m_detailsText = nullptr;
    QPointer<QObject> m_openReceiver;
    QByteArray m_openSignal;
    QByteArray m_openMember;
};

Q_DECLARE_OPERATORS_FOR_FLAGS(CMessageBox::StandardButtons)
Q_DECLARE_OPERATORS_FOR_FLAGS(CMessageBox::Options)
