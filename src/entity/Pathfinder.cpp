#include "entity/Pathfinder.h"

#include "common/Config.h"
#include "common/Grid.h"

#include <queue>

namespace square_wave {

namespace {

// 从 to 反向 BFS，得到每格到 to 的距离。
Grid<int> distanceField(const WorldView& world, Vec2i to) {
    Grid<int> dist(Config::mapWidth, Config::mapHeight, -1);
    if (!world.contains(to) || world.isWall(to) || !dist.contains(to)) return dist;
    std::queue<Vec2i> frontier;
    dist[to] = 0;
    frontier.push(to);
    while (!frontier.empty()) {
        const Vec2i p = frontier.front();
        frontier.pop();
        for (Direction d : kAllDirections) {
            const Vec2i n = p + toVec(d);
            if (!dist.contains(n) || !world.contains(n) || world.isWall(n) || dist[n] >= 0) continue;
            dist[n] = dist[p] + 1;
            frontier.push(n);
        }
    }
    return dist;
}

} // namespace

std::optional<Vec2i> Pathfinder::nextStep(const WorldView& world, Vec2i from, Vec2i to) {
    if (from == to) return std::nullopt;
    const Grid<int> dist = distanceField(world, to);
    if (!dist.contains(from) || dist[from] < 0) return std::nullopt;
    for (Direction d : kAllDirections) {
        const Vec2i n = from + toVec(d);
        if (dist.contains(n) && dist[n] >= 0 && dist[n] == dist[from] - 1) return n;
    }
    return std::nullopt;
}

int Pathfinder::distance(const WorldView& world, Vec2i from, Vec2i to) {
    const Grid<int> dist = distanceField(world, to);
    return dist.contains(from) ? dist[from] : -1;
}

} // namespace square_wave
