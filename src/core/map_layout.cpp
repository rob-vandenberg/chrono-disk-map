#include "core/map_layout.h"

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// map_layout.cpp 0.1.13

// --- Version history ----------------------------------------------------
// v0.1.13: The sizes an applied filter shows; nothing that matches is one block
// v0.0.10: The free and unknown space blocks of a partition
// v0.0.5: Initial release

namespace {

struct Item
{
    NodeIndex node;         // noNode: the rest, too small to draw, or a free or unknown space block
    double weight;
    MapBlock::Kind special = MapBlock::Kind::file;  // freeSpace or unknownSpace for those blocks
};

class Layouter
{
public:
    Layouter(const FileTree& tree, const LayoutSettings& settings, MapLayout& layout)
        : m_tree(tree), m_settings(settings), m_layout(layout)
    {
        // "Element proportions": the shape the rectangles lean to, from 1:4 (tall) over square to 4:1 (wide)
        m_preferredShape = std::pow(2.0, (std::clamp(settings.proportion, 0.0, 1.0) - 0.5) * 4.0);
    }

    void placeFolder(NodeIndex folder, const QRectF& rect, int level, int blockIndex, bool isFocus = false);
    qint64 sizeOf(NodeIndex node) const
    {
        if (!m_settings.shownSizes)
            return m_tree.node(node).diskSize;
        return node < m_settings.shownSizes->size() ? (*m_settings.shownSizes)[node] : 0;
    }

private:
    std::vector<Item> itemsOf(NodeIndex folder, const QRectF& rect, bool isFocus) const;
    void squarify(const std::vector<Item>& items, QRectF rect, int level, int parentBlock);
    double shapeCost(double width, double height) const;
    void placeItem(const Item& item, const QRectF& rect, int level, int parentBlock);

    const FileTree& m_tree;
    const LayoutSettings& m_settings;
    MapLayout& m_layout;
    double m_preferredShape = 1;
};

std::vector<Item> Layouter::itemsOf(NodeIndex folder, const QRectF& rect, bool isFocus) const
{
    // The focus of a partition may hold the free and unknown space as blocks of their own (chapter 11)
    const double freeSpace = isFocus ? static_cast<double>(std::max<qint64>(0, m_settings.freeSpace)) : 0.0;
    const double unknownSpace = isFocus ? static_cast<double>(std::max<qint64>(0, m_settings.unknownSpace)) : 0.0;
    const double content = static_cast<double>(sizeOf(folder));
    const double total = content + freeSpace + unknownSpace;
    const double area = rect.width() * rect.height();
    // An element whose area would stay below a quarter of the smallest block can never be drawn: such elements are
    // gathered into one rest at the end, so a folder of a hundred thousand files costs no sorting of them all
    const double smallestWeight = total > 0 ? total * (m_settings.minimumSize * m_settings.minimumSize / 4.0) / area
                                            : 0;
    std::vector<Item> items;
    double rest = 0;
    double sum = 0;
    for (NodeIndex child = m_tree.node(folder).firstChild; child != noNode; child = m_tree.node(child).nextSibling) {
        const double weight = static_cast<double>(sizeOf(child));
        if (weight <= 0)
            continue;
        sum += weight;
        if (weight < smallestWeight)
            rest += weight;
        else
            items.push_back({child, weight});
    }
    if (freeSpace > 0)
        items.push_back({noNode, freeSpace, MapBlock::Kind::freeSpace});
    if (unknownSpace > 0)
        items.push_back({noNode, unknownSpace, MapBlock::Kind::unknownSpace});
    sum += freeSpace + unknownSpace;
    if (m_settings.sortItems) {
        std::stable_sort(items.begin(), items.end(),
                         [](const Item& left, const Item& right) { return left.weight > right.weight; });
    }
    // The folder's own entry takes space too: it stays part of the background, like the rest
    rest += std::max(0.0, total - sum);
    if (rest > 0)
        items.push_back({noNode, rest});
    return items;
}

double Layouter::shapeCost(double width, double height) const
{
    if (width <= 0 || height <= 0)
        return 1e300;
    const double shape = (width / height) / m_preferredShape;
    return std::max(shape, 1.0 / shape);
}

void Layouter::squarify(const std::vector<Item>& items, QRectF rect, int level, int parentBlock)
{
    double remaining = 0;
    for (const Item& item : items)
        remaining += item.weight;
    std::size_t start = 0;
    while (start < items.size() && rect.width() > 0 && rect.height() > 0 && remaining > 0) {
        const double scale = rect.width() * rect.height() / remaining;  // area per unit of weight
        const bool column = rect.width() >= rect.height();               // the row runs along the shorter side
        const double length = column ? rect.height() : rect.width();
        // The worst shape in a row of items start..end-1 with this total weight
        auto rowCost = [&](std::size_t end, double rowWeight) {
            const double thickness = rowWeight * scale / length;
            double cost = 0;
            for (std::size_t index : {start, end - 1}) {
                const double along = items[index].weight * scale / thickness;
                cost = std::max(cost, column ? shapeCost(thickness, along) : shapeCost(along, thickness));
            }
            return cost;
        };
        std::size_t end = start + 1;
        double rowWeight = items[start].weight;
        double cost = rowCost(end, rowWeight);
        while (end < items.size()) {
            const double nextCost = rowCost(end + 1, rowWeight + items[end].weight);
            if (nextCost > cost)
                break;
            rowWeight += items[end].weight;
            cost = nextCost;
            ++end;
        }
        // Lay the row out, then go on in the rest of the rectangle
        const double thickness = rowWeight * scale / length;
        double offset = 0;
        for (std::size_t index = start; index < end; ++index) {
            const double along = items[index].weight * scale / thickness;
            const QRectF itemRect = column ? QRectF(rect.left(), rect.top() + offset, thickness, along)
                                           : QRectF(rect.left() + offset, rect.top(), along, thickness);
            offset += along;
            placeItem(items[index], itemRect, level, parentBlock);
        }
        if (column)
            rect.setLeft(rect.left() + thickness);
        else
            rect.setTop(rect.top() + thickness);
        remaining -= rowWeight;
        start = end;
    }
}

void Layouter::placeItem(const Item& item, const QRectF& rect, int level, int parentBlock)
{
    if (item.special != MapBlock::Kind::file) {
        if (rect.width() < m_settings.minimumSize || rect.height() < m_settings.minimumSize)
            return;
        MapBlock block;
        block.kind = item.special;
        block.size = static_cast<qint64>(item.weight);
        block.rect = rect;
        block.level = level;
        block.parentBlock = parentBlock;
        m_layout.blocks.push_back(block);
        return;
    }
    if (item.node == noNode)
        return;  // the rest: too small to draw
    if (rect.width() < m_settings.minimumSize || rect.height() < m_settings.minimumSize)
        return;  // its space stays part of its folder's background (SPECIFICATION.md 5.2.4)
    const Node& node = m_tree.node(item.node);
    MapBlock block;
    block.node = item.node;
    block.rect = rect;
    block.level = level;
    block.parentBlock = parentBlock;
    if (!node.isFolder()) {
        block.kind = MapBlock::Kind::file;
        m_layout.blocks.push_back(block);
        return;
    }
    // A folder is drawn open, with its content, unless it is at the last level, has no content to show, or has no
    // room for its header and content (chapter 7)
    const QRectF inside = contentRect(rect, m_settings);
    const bool room = inside.width() >= m_settings.minimumSize && inside.height() >= m_settings.minimumSize;
    const bool open = level < m_settings.detailLevel && room && node.firstChild != noNode;
    block.kind = open ? MapBlock::Kind::openFolder : MapBlock::Kind::closedFolder;
    m_layout.blocks.push_back(block);
    if (open)
        placeFolder(item.node, inside, level + 1, static_cast<int>(m_layout.blocks.size()) - 1);
}

void Layouter::placeFolder(NodeIndex folder, const QRectF& rect, int level, int blockIndex, bool isFocus)
{
    squarify(itemsOf(folder, rect, isFocus), rect, level, blockIndex);
}

}  // namespace

QRectF contentRect(const QRectF& folderRect, const LayoutSettings& settings)
{
    return folderRect.adjusted(settings.padding, settings.headerHeight, -settings.padding, -settings.padding);
}

int MapLayout::blockAt(const QPointF& point) const
{
    // Content follows its folder, so the last block that holds the point is the deepest one
    for (int index = static_cast<int>(blocks.size()) - 1; index >= 0; --index) {
        if (blocks[static_cast<std::size_t>(index)].rect.contains(point))
            return index;
    }
    return -1;
}

MapLayout layoutMap(const FileTree& tree, NodeIndex focus, const QRectF& area, const LayoutSettings& settings)
{
    MapLayout layout;
    if (focus == noNode || area.isEmpty())
        return layout;
    MapBlock top;
    top.node = focus;
    top.rect = area;
    top.level = 0;
    top.kind = tree.node(focus).isFolder() ? MapBlock::Kind::openFolder : MapBlock::Kind::file;
    // Nothing matches the filter: the focus is one block with its name and "0b" (SPECIFICATION.md 8.4)
    if (top.kind == MapBlock::Kind::openFolder && settings.shownSizes
        && (focus >= settings.shownSizes->size() || (*settings.shownSizes)[focus] <= 0))
        top.kind = MapBlock::Kind::closedFolder;
    layout.blocks.push_back(top);
    if (top.kind == MapBlock::Kind::openFolder) {
        Layouter layouter(tree, settings, layout);
        // The focus's header is the line across the top of the map (5.1.3); its content fills the rest
        const QRectF inside = area.adjusted(0, settings.headerHeight, 0, 0);
        layouter.placeFolder(focus, inside, 1, 0, true);
    }
    return layout;
}
