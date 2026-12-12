#pragma once

#include <QMargins>
#include <QSize>

class QAbstractButton;
class QBoxLayout;
class QGridLayout;
class QHeaderView;
class QLayout;
class QToolBar;
class QWidget;

// --- Version ------------------------------------------------------------
// scaled_sizes.h 1.0.28

// --- Version history ----------------------------------------------------
// v1.0.28: Copied whole from Chrono IP Scanner 1.5.131 (application-requirements.md 9.3.4, 10.3)
// v0.0.3: Initial release, adapted from Chrono Rename
namespace chrono_disk_map {

// Sizes at 100%, each of which follows the scale in use while the program runs (Chrono Rename's D-030).

void setScaledMargins(QLayout* layout, const QMargins& margins);
void setScaledMargins(QWidget* widget, const QMargins& margins);
void setScaledSpacing(QLayout* layout, int spacing);
void addScaledSpacing(QBoxLayout* layout, int size);
void setScaledColumnMinimumWidth(QGridLayout* layout, int column, int width);
void setScaledFixedWidth(QWidget* widget, int width);
void setScaledFixedSize(QWidget* widget, const QSize& size);
void setScaledMinimumWidth(QWidget* widget, int width);
void setScaledMinimumHeight(QWidget* widget, int height);
void setScaledMaximumWidth(QWidget* widget, int width);
void setScaledIconSize(QAbstractButton* button, int size);
void setScaledIconSize(QToolBar* bar, int size);

// The first size of a window, and then the size the person gave it, each times the scale, as far as the screen goes.
// A size without a height gets the height the window asks for.
void setScaledWindowSize(QWidget* window, const QSize& size);
// The width of a column, and then the one the person gave it, each times the scale.
void setScaledSection(QHeaderView* header, int section, int width);

} // namespace chrono_disk_map
