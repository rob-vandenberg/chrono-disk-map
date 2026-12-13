#pragma once

#include "core/file_tree.h"

#include "fixed_dialog.h"

// --- Version ------------------------------------------------------------
// properties_dialog.h 1.0.42

// --- Version history ----------------------------------------------------
// v1.0.42: A FixedDialog
// v0.1.16: Initial release

// The Properties of an element (SPECIFICATION.md 6.5): name, place, kind, size, size on disk, items of a folder,
// owner, permissions and its times. The sizes are the scan's, the rest is read from the disk when it opens.
class PropertiesDialog : public chrono_disk_map::FixedDialog
{
    Q_OBJECT

public:
    QSize sizeHint() const override;
    PropertiesDialog(const FileTree& tree, NodeIndex node, QWidget* parent = nullptr);
    // A value as the window shows it, by its label ("Size:"), for the tests
    QString valueOf(const QString& label) const;
};
