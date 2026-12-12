#pragma once

#include <QByteArray>
#include <QFont>

#include <optional>

class QFontDialog;
class QWidget;

// --- Version ------------------------------------------------------------
// exact_font.h 1.0.28

// --- Version history ----------------------------------------------------
// v1.0.28: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 9.3.4, 10.3)
// v0.0.3: Initial release, adapted from Chrono Rename
namespace chrono_disk_map {

// Qt draws a font in whole pixels only, so 80% and 85% can be the same text. The program's own fonts come out at every
// size: the next whole size is drawn from a copy of the font, in memory, that says of itself how much larger or
// smaller it is (Chrono Rename's D-030).

// This font, so large: in pixels, with parts of them. Fonts that are not the program's own come out in whole pixels.
QFont exactFont(const QFont& font, double pixels);
// How large it really is drawn.
double exactPixelSize(const QFont& font);
// The font as it is named without any of this.
QFont plainFont(const QFont& font);
// The copies are nothing to choose.
void hideExactFonts(QFontDialog& dialog);
// Asks the person for a font, starting from this one. None when it was canceled.
std::optional<QFont> chooseFont(QWidget* parent, const QFont& font, const QString& title, bool monospaced = false);
// From here on other sizes are asked for; the copies that were only for the sizes before are let go by the second.
void startNewExactFonts();
void forgetUnusedExactFonts();

// The font file with this many units to its size instead of its own, under this name. Empty when it is no such file.
QByteArray fontWithUnits(const QByteArray& file, int units, const QString& family);
int unitsOfFont(const QByteArray& file);

} // namespace chrono_disk_map
