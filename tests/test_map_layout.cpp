#include "core/map_layout.h"

#include <QTest>

// --- Version ------------------------------------------------------------
// test_map_layout.cpp 0.0.10

// --- Version history ----------------------------------------------------
// v0.0.10: The free and unknown space blocks
// v0.0.5: Initial release: the squarified map of SPECIFICATION.md 5.2 and chapter 7

class TestMapLayout : public QObject
{
    Q_OBJECT

private slots:
    void every_element_gets_an_area_in_proportion_to_its_size();
    void the_largest_element_comes_first_at_the_top_left();
    void a_block_below_the_minimum_size_is_not_drawn();
    void folders_at_the_last_level_are_closed();
    void the_deepest_block_under_a_point_is_found();
    void the_proportion_setting_changes_the_shapes();
    void free_and_unknown_space_are_blocks_of_their_own();

private:
    static EntryData entry(const char* name, qint64 diskSize, bool folder = false);
    static const MapBlock* blockOf(const MapLayout& layout, NodeIndex node);
};

EntryData TestMapLayout::entry(const char* name, qint64 diskSize, bool folder)
{
    EntryData data;
    data.name = name;
    data.diskSize = diskSize;
    data.size = diskSize;
    data.flags = folder ? NodeFlag::folder : 0;
    return data;
}

const MapBlock* TestMapLayout::blockOf(const MapLayout& layout, NodeIndex node)
{
    for (const MapBlock& block : layout.blocks) {
        if (block.node == node)
            return &block;
    }
    return nullptr;
}

void TestMapLayout::every_element_gets_an_area_in_proportion_to_its_size()
{
    FileTree tree(entry("/", 0, true));
    const NodeIndex first = tree.appendChildren(tree.root(), {entry("a", 6000), entry("b", 3000), entry("c", 1000)});
    LayoutSettings settings;
    const QRectF area(0, 0, 413, 213);  // 400 x 200 below the 13 pixel header... and the width stays 413
    const MapLayout layout = layoutMap(tree, tree.root(), area, settings);
    const double content = 413.0 * 200.0;
    for (int index = 0; index < 3; ++index) {
        const MapBlock* block = blockOf(layout, first + static_cast<NodeIndex>(index));
        QVERIFY(block);
        const double share = static_cast<double>(tree.node(block->node).diskSize) / 10000.0;
        QVERIFY(qAbs(block->rect.width() * block->rect.height() - share * content) < 1.0);
        QVERIFY(area.adjusted(0, 13, 0, 0).contains(block->rect.adjusted(0.01, 0.01, -0.01, -0.01)));
    }
}

void TestMapLayout::the_largest_element_comes_first_at_the_top_left()
{
    FileTree tree(entry("/", 0, true));
    const NodeIndex first = tree.appendChildren(tree.root(), {entry("small", 100), entry("big", 9000)});
    const MapLayout layout = layoutMap(tree, tree.root(), QRectF(0, 0, 300, 213), LayoutSettings{});
    const MapBlock* big = blockOf(layout, first + 1);
    QCOMPARE(big->rect.topLeft(), QPointF(0, 13));
    QCOMPARE(layout.blocks[1].node, first + 1);
}

void TestMapLayout::a_block_below_the_minimum_size_is_not_drawn()
{
    FileTree tree(entry("/", 0, true));
    const NodeIndex first = tree.appendChildren(tree.root(), {entry("big", 1000000), entry("tiny", 1)});
    const MapLayout layout = layoutMap(tree, tree.root(), QRectF(0, 0, 300, 213), LayoutSettings{});
    QVERIFY(blockOf(layout, first) != nullptr);
    QVERIFY(blockOf(layout, first + 1) == nullptr);
}

void TestMapLayout::folders_at_the_last_level_are_closed()
{
    FileTree tree(entry("/", 0, true));
    NodeIndex folder = tree.root();
    std::vector<NodeIndex> chain;
    for (const char* name : {"one", "two", "three", "four"}) {
        folder = tree.appendChildren(folder, {entry(name, 0, true), entry("file", 1000)});
        chain.push_back(folder);
    }
    LayoutSettings settings;
    settings.detailLevel = 3;
    const MapLayout layout = layoutMap(tree, tree.root(), QRectF(0, 0, 1000, 800), settings);
    QCOMPARE(blockOf(layout, chain[0])->kind, MapBlock::Kind::openFolder);
    QCOMPARE(blockOf(layout, chain[1])->kind, MapBlock::Kind::openFolder);
    QCOMPARE(blockOf(layout, chain[2])->kind, MapBlock::Kind::closedFolder);
    QCOMPARE(blockOf(layout, chain[2])->level, 3);
    QVERIFY(blockOf(layout, chain[3]) == nullptr);
    settings.detailLevel = 4;
    QCOMPARE(blockOf(layoutMap(tree, tree.root(), QRectF(0, 0, 1000, 800), settings), chain[2])->kind,
             MapBlock::Kind::openFolder);
}

void TestMapLayout::the_deepest_block_under_a_point_is_found()
{
    FileTree tree(entry("/", 0, true));
    const NodeIndex folder = tree.appendChildren(tree.root(), {entry("folder", 0, true)});
    const NodeIndex file = tree.appendChildren(folder, {entry("file", 1000)});
    const MapLayout layout = layoutMap(tree, tree.root(), QRectF(0, 0, 400, 300), LayoutSettings{});
    const MapBlock* fileBlock = blockOf(layout, file);
    QCOMPARE(layout.blocks[static_cast<std::size_t>(layout.blockAt(fileBlock->rect.center()))].node, file);
    const MapBlock* folderBlock = blockOf(layout, folder);
    const QPointF header(folderBlock->rect.left() + 5, folderBlock->rect.top() + 5);
    QCOMPARE(layout.blocks[static_cast<std::size_t>(layout.blockAt(header))].node, folder);
}

void TestMapLayout::the_proportion_setting_changes_the_shapes()
{
    FileTree tree(entry("/", 0, true));
    std::vector<EntryData> files;
    for (int index = 0; index < 20; ++index)
        files.push_back(entry("file", 1000));
    tree.appendChildren(tree.root(), files);
    auto averageShape = [&](double proportion) {
        LayoutSettings settings;
        settings.proportion = proportion;
        const MapLayout layout = layoutMap(tree, tree.root(), QRectF(0, 0, 800, 613), settings);
        double sum = 0;
        for (std::size_t index = 1; index < layout.blocks.size(); ++index)
            sum += layout.blocks[index].rect.width() / layout.blocks[index].rect.height();
        return sum / static_cast<double>(layout.blocks.size() - 1);
    };
    QVERIFY(averageShape(0.0) < averageShape(0.5));
    QVERIFY(averageShape(0.5) < averageShape(1.0));
}

void TestMapLayout::free_and_unknown_space_are_blocks_of_their_own()
{
    FileTree tree(entry("/", 0, true));
    tree.appendChildren(tree.root(), {entry("data", 2000)});
    LayoutSettings settings;
    settings.freeSpace = 6000;
    settings.unknownSpace = 2000;
    const MapLayout layout = layoutMap(tree, tree.root(), QRectF(0, 0, 413, 213), settings);
    const double content = 413.0 * 200.0;
    int found = 0;
    for (const MapBlock& block : layout.blocks) {
        if (block.kind == MapBlock::Kind::freeSpace) {
            ++found;
            QCOMPARE(block.size, qint64(6000));
            QVERIFY(qAbs(block.rect.width() * block.rect.height() - 0.6 * content) < 1.0);
            QCOMPARE(block.rect.topLeft(), QPointF(0, 13));  // the largest, first
        }
        if (block.kind == MapBlock::Kind::unknownSpace) {
            ++found;
            QVERIFY(qAbs(block.rect.width() * block.rect.height() - 0.2 * content) < 1.0);
        }
    }
    QCOMPARE(found, 2);
}

QTEST_GUILESS_MAIN(TestMapLayout)
#include "test_map_layout.moc"
