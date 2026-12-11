#pragma once

#include "core/file_tree.h"

#include <QString>
#include <memory>

// --- Version ------------------------------------------------------------
// snapshot.h 0.2.19

// --- Version history ----------------------------------------------------
// v0.2.19: Initial release

// A snapshot (SPECIFICATION.md 13.2): a master scan below a focus kept in a binary file of our own format,
// ".cdmsnap": names, sizes, dates, attributes and tags.

// Writes the focus and everything below it. False, with the reason, when the file cannot be written; an existing
// file is then left as it was.
bool writeSnapshot(const QString& path, const FileTree& tree, NodeIndex focus, QString* error);

// Reads a snapshot into a tree whose root holds the path the focus had. Null, with the reason, when the file is no
// snapshot of ours or is damaged.
std::unique_ptr<FileTree> readSnapshot(const QString& path, QString* error);

// Only the start of the file: it is a snapshot of ours, in a version this program reads
bool looksLikeSnapshot(const QString& path, QString* error);
