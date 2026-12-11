#pragma once

#include "core/file_tree.h"

#include <QWidget>

// --- Version ------------------------------------------------------------
// view_window.h 0.0.8

// --- Version history ----------------------------------------------------
// v0.0.8: Initial release

struct AppSettings;
class MapWidget;
class QLabel;
class QLineEdit;
class QPushButton;
class Scanner;

// One view (SPECIFICATION.md 5.1, chapter 12): the filter row and the map of one focus of a master scan. Its title is
// "<path> - full scan..." while the scan runs and "<path> - Ready" after.
class ViewWindow : public QWidget
{
    Q_OBJECT

public:
    ViewWindow(const AppSettings& settings, Scanner* scanner, NodeIndex focus, QWidget* parent = nullptr);

    Scanner* scanner() const { return m_scanner; }
    MapWidget* map() const { return m_map; }
    QString statusText() const;
    // Shows the scan's state in the title and the filter row's status
    void updateState();

private:
    Scanner* m_scanner = nullptr;
    MapWidget* m_map = nullptr;
    QLineEdit* m_filter = nullptr;
    QPushButton* m_filterButton = nullptr;
    QLabel* m_status = nullptr;
};
