#pragma once

#include "core/file_tree.h"

#include <QDialog>

// --- Version ------------------------------------------------------------
// properties_dialog.h 0.1.16

// --- Version history ----------------------------------------------------
// v0.1.16: Initial release

// The Properties of an element (SPECIFICATION.md 6.5): name, place, kind, size, size on disk, items of a folder,
// owner, permissions and its times. The sizes are the scan's, the rest is read from the disk when it opens.
class PropertiesDialog : public QDialog
{
    Q_OBJECT

public:
    PropertiesDialog(const FileTree& tree, NodeIndex node, QWidget* parent = nullptr);
    // A value as the window shows it, by its label ("Size:"), for the tests
    QString valueOf(const QString& label) const;
};
