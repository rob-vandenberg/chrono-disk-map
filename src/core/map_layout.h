#pragma once

#include "core/file_tree.h"

#include <QRectF>
#include <vector>

// --- Version ------------------------------------------------------------
// map_layout.h 0.0.5

// --- Version history ----------------------------------------------------
// v0.0.5: Initial release

// How a map is laid out (SPECIFICATION.md 5.1, 5.2, chapter 7, 14.1).
struct LayoutSettings
{
    int detailLevel = 3;            // the levels below the focus drawn with their own blocks, 1 to 15
    double minimumSize = 8;         // a block narrower or lower than this is not drawn (pixels)
    double proportion = 0.55;       // "Element proportions": 0 tall ... 1 wide; 0.5 prefers squares
    bool sortItems = true;          // the larger elements first (top left)
    double headerHeight = 13;       // the header strip of an open folder (pixels)
    double padding = 2;             // between a folder's border and its content (pixels)
};

// One block of the map.
struct MapBlock
{
    enum class Kind { file, openFolder, closedFolder };

    NodeIndex node = noNode;
    QRectF rect;
    int level = 0;                  // 0 the focus, 1 its children, ...
    Kind kind = Kind::file;
    int parentBlock = -1;           // the index of the block of its folder in the layout, -1 for the focus
};

// Every block of a map: the focus first, each folder before its content.
struct MapLayout
{
    std::vector<MapBlock> blocks;
    // The block that holds a point, the deepest one; -1 when none
    int blockAt(const QPointF& point) const;
};

// Lays out a folder and what is below it in a rectangle as a squarified treemap: every element gets an area in
// proportion to its size on disk. The focus itself gets the whole rectangle, with its header across the top.
MapLayout layoutMap(const FileTree& tree, NodeIndex focus, const QRectF& area, const LayoutSettings& settings);

// The rectangle inside an open folder's block where its content is laid out.
QRectF contentRect(const QRectF& folderRect, const LayoutSettings& settings);
