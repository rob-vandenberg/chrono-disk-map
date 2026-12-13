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

#pragma once

#include <QColor>
#include <QDialog>
#include <QIcon>
#include <QString>

#include <functional>

class QFrame;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QScrollBar;

// --- Version ------------------------------------------------------------
// c_about_box.h 1.0.0

// --- Version history ----------------------------------------------------
// 1.0.0: Initial release, written from the application requirements, chapter 16

// The About window of the application requirements, chapter 16: the program's icon, name and version, copyright and
// repository link, the license in a field of its own with its scroll bar beside it, Check for Update and Close.
// It is a window, not a dialog box: it can be resized, and the program keeps its size and place (section 2.3).
// Every size is given at 100% and goes through the program's scaling (setScaling). The look of the scroll bar and the
// buttons comes from the program's own style; the colours from the program's palette, and the license field's
// border from setFrameColour. See README.md.
class CAboutBox : public QDialog
{
    Q_OBJECT

public:
    struct Program
    {
        QString displayName;     // the program's display name, without the version
        QString version;         // without "v" in front
        int firstReleaseYear = 0;
        QString repositoryUrl;   // empty: no link line and no Check for Update button
        QIcon icon;              // the application icon
        QString licenseFile;     // the full path of the file LICENSE of the installation package
    };

    explicit CAboutBox(const Program& program, QWidget* parent = nullptr);

    // The program's own: a size at 100% to the size at its UI scaling now. Without it, CAboutBox draws at 100%.
    static void setScaling(std::function<int(int)> scaled);
    // The palette's `frame` colour of the theme now (section 9.2). Without it, the master's dark or light value.
    static void setFrameColour(std::function<QColor()> frameColour);
    // The corner radius of the program's group frames, at 100%. Without it, 4.
    static void setFrameRadius(qreal pixelsAtFullSize);

    void setUpdateAnswer(const QString& text);  // the answer beside Check for Update
    void rescale();                             // call after the program's UI scaling changed
    void retranslate();                         // also called by itself on QEvent::LanguageChange

signals:
    void checkForUpdateRequested();

protected:
    void changeEvent(QEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    static int scaled(int pixelsAtFullSize);
    void followRange(int least, int most);

    Program m_program;
    QLabel* m_icon = nullptr;
    QLabel* m_nameLine = nullptr;
    QLabel* m_copyrightLine = nullptr;
    QLabel* m_linkLine = nullptr;
    QWidget* m_lines = nullptr;
    QWidget* m_iconGap = nullptr;
    QWidget* m_belowIcon = nullptr;
    QFrame* m_field = nullptr;
    QPlainTextEdit* m_text = nullptr;
    QWidget* m_barGap = nullptr;
    QScrollBar* m_bar = nullptr;
    QWidget* m_aboveButtons = nullptr;
    QPushButton* m_checkButton = nullptr;
    QWidget* m_answerGap = nullptr;
    QLabel* m_answer = nullptr;
    QPushButton* m_closeButton = nullptr;
};
