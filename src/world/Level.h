#pragma once

#include "common/Grid.h"
#include "common/Vec2i.h"

#include <string>
#include <utility>
#include <vector>

namespace square_wave {

enum class Tile { Floor, Wall, Exit };

struct Cell {
    Tile tile = Tile::Floor;
    bool movable = false; // '=' 可移动墙
    int flash = 0;        // 剩余发光回合
};

enum class ItemKind { Damage, Pierce, Silent };

struct ItemSpawn {
    Vec2i position;
    ItemKind kind = ItemKind::Damage;
};

// 关卡文件里读出的初始布局。
struct LevelLayout {
    std::string name;
    Vec2i playerStart;
    std::vector<Vec2i> hunters;
    std::vector<Vec2i> wardens;
    std::vector<Vec2i> fragments;
    std::vector<ItemSpawn> items;
    std::vector<Vec2i> exits;
    std::vector<std::pair<int, Vec2i>> patrolPoints; // (编号 1-9, 位置)
};

// 地图：格子网格 + 初始布局。格子数组私有，只能通过下面的函数读写。
class Level {
public:
    Level() = default;
    Level(Grid<Cell> cells, LevelLayout layout);

    int width() const { return cells_.width(); }
    int height() const { return cells_.height(); }
    bool contains(Vec2i p) const { return cells_.contains(p); }
    // 界外也当作墙，调用方不用单独判断越界。
    bool isWall(Vec2i p) const;
    const Cell& cellAt(Vec2i p) const { return cells_[p]; }
    const LevelLayout& layout() const { return layout_; }

    std::vector<Vec2i> movableWalls() const;
    // 把一面可移动墙挪到相邻空地；不合法时返回 false 且不做任何修改。
    bool moveWall(Vec2i from, Vec2i to);

    void illuminate(Vec2i p, int turns);
    void decayFlashes();
    void clearFlashes();

private:
    Grid<Cell> cells_;
    LevelLayout layout_;
};

} // namespace square_wave
