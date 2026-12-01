#include "world/Level.h"

#include <algorithm>

namespace square_wave {

Level::Level(Grid<Cell> cells, LevelLayout layout)
    : cells_(std::move(cells)), layout_(std::move(layout)) {}

bool Level::isWall(Vec2i p) const {
    return !cells_.contains(p) || cells_[p].tile == Tile::Wall;
}

std::vector<Vec2i> Level::movableWalls() const {
    std::vector<Vec2i> result;
    for (int y = 0; y < height(); ++y) {
        for (int x = 0; x < width(); ++x) {
            const Cell& c = cells_(x, y);
            if (c.tile == Tile::Wall && c.movable) result.push_back({x, y});
        }
    }
    return result;
}

bool Level::moveWall(Vec2i from, Vec2i to) {
    if (!contains(from) || !contains(to) || manhattan(from, to) != 1) return false;
    Cell& source = cells_[from];
    Cell& target = cells_[to];
    if (source.tile != Tile::Wall || !source.movable || target.tile != Tile::Floor) return false;
    std::swap(source, target);
    return true;
}

void Level::illuminate(Vec2i p, int turns) {
    if (!contains(p)) return;
    Cell& c = cells_[p];
    c.flash = std::max(c.flash, turns);
}

void Level::decayFlashes() {
    for (int y = 0; y < height(); ++y)
        for (int x = 0; x < width(); ++x)
            if (cells_(x, y).flash > 0) --cells_(x, y).flash;
}

void Level::clearFlashes() {
    for (int y = 0; y < height(); ++y)
        for (int x = 0; x < width(); ++x) cells_(x, y).flash = 0;
}

} // namespace square_wave
