#include "world/WallShifter.h"

#include "common/Config.h"
#include "common/Grid.h"

#include <algorithm>
#include <array>
#include <queue>

namespace square_wave {

bool WallShifter::allReachable(const Level& level, Vec2i from, const std::vector<Vec2i>& targets) {
    if (level.isWall(from)) return false;
    Grid<char> seen(level.width(), level.height(), 0);
    std::queue<Vec2i> frontier;
    frontier.push(from);
    seen[from] = 1;
    while (!frontier.empty()) {
        const Vec2i p = frontier.front();
        frontier.pop();
        for (Direction d : kAllDirections) {
            const Vec2i n = p + toVec(d);
            if (level.isWall(n) || seen[n]) continue;
            seen[n] = 1;
            frontier.push(n);
        }
    }
    return std::all_of(targets.begin(), targets.end(),
                       [&](Vec2i t) { return level.contains(t) && seen[t]; });
}

bool WallShifter::shift(Level& level, Vec2i player, const std::vector<Vec2i>& blocked,
                        const std::vector<Vec2i>& targets, std::mt19937& random) const {
    struct Move {
        Vec2i from;
        Vec2i to;
    };
    std::vector<Move> moves;

    auto isBlocked = [&](Vec2i p) {
        if (p == player) return true;
        return std::find(blocked.begin(), blocked.end(), p) != blocked.end();
    };
    auto onBorder = [&](Vec2i p) {
        return p.x <= 0 || p.y <= 0 || p.x >= level.width() - 1 || p.y >= level.height() - 1;
    };

    std::vector<Vec2i> walls = level.movableWalls();
    std::shuffle(walls.begin(), walls.end(), random);
    std::uniform_int_distribution<int> percent(0, 99);

    for (Vec2i wall : walls) {
        if (percent(random) >= Config::wallShiftChancePercent) continue;
        std::array<Direction, 4> dirs{Direction::Up, Direction::Right, Direction::Down, Direction::Left};
        std::shuffle(dirs.begin(), dirs.end(), random);
        for (Direction d : dirs) {
            const Vec2i to = wall + toVec(d);
            if (!level.contains(to) || onBorder(to) || isBlocked(to)) continue;
            if (level.cellAt(to).tile != Tile::Floor) continue;
            if (level.moveWall(wall, to)) {
                moves.push_back({wall, to});
                break;
            }
        }
    }

    if (moves.empty()) return false;
    if (allReachable(level, player, targets)) return true;

    // 不连通：倒序撤销，地图完全恢复原样。
    for (auto it = moves.rbegin(); it != moves.rend(); ++it) level.moveWall(it->to, it->from);
    return false;
}

} // namespace square_wave
