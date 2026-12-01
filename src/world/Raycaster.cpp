#include "world/Raycaster.h"

#include "common/Grid.h"

#include <cstdlib>

namespace square_wave {

std::vector<Vec2i> Raycaster::perimeterTargets(Vec2i origin, int radius) {
    std::vector<Vec2i> targets;
    if (radius <= 0) return targets;
    for (int dx = -radius; dx <= radius; ++dx) {
        targets.push_back(origin + Vec2i{dx, -radius});
        targets.push_back(origin + Vec2i{dx, radius});
    }
    for (int dy = -radius + 1; dy <= radius - 1; ++dy) {
        targets.push_back(origin + Vec2i{-radius, dy});
        targets.push_back(origin + Vec2i{radius, dy});
    }
    return targets;
}

std::vector<Vec2i> Raycaster::line(Vec2i from, Vec2i to) {
    std::vector<Vec2i> points;
    int dx = std::abs(to.x - from.x);
    int dy = -std::abs(to.y - from.y);
    const int sx = from.x < to.x ? 1 : -1;
    const int sy = from.y < to.y ? 1 : -1;
    int err = dx + dy;
    Vec2i p = from;
    while (p != to) {
        const int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            p.x += sx;
        }
        if (e2 <= dx) {
            err += dx;
            p.y += sy;
        }
        points.push_back(p);
    }
    return points;
}

ScanResult Raycaster::cast(const Level& level, const PulseSpec& pulse) const {
    ScanResult result;
    Grid<char> wallSeen(level.width(), level.height(), 0);
    Grid<char> cellSeen(level.width(), level.height(), 0);

    auto markWall = [&](Vec2i p) {
        if (level.contains(p) && !wallSeen[p]) {
            wallSeen[p] = 1;
            result.illuminatedWalls.push_back(p);
        }
    };

    for (Vec2i target : perimeterTargets(pulse.origin, pulse.radius)) {
        int pierce = pulse.pierceCount;
        Vec2i previous = pulse.origin;
        for (Vec2i p : line(pulse.origin, target)) {
            if (!level.contains(p)) break;

            // 斜向一步：如果左右两侧都是墙（对角缝隙），射线挤不过去。
            const Vec2i step = p - previous;
            if (step.x != 0 && step.y != 0) {
                const Vec2i sideA = previous + Vec2i{step.x, 0};
                const Vec2i sideB = previous + Vec2i{0, step.y};
                if (level.isWall(sideA) && level.isWall(sideB)) {
                    if (pierce > 0) {
                        --pierce;
                        markWall(sideA);
                    } else {
                        markWall(sideA);
                        markWall(sideB);
                        break;
                    }
                }
            }

            if (level.isWall(p)) {
                markWall(p);
                if (pierce > 0) {
                    --pierce;
                    previous = p;
                    continue;
                }
                break;
            }

            if (!cellSeen[p]) {
                cellSeen[p] = 1;
                result.visitedCells.push_back(p);
            }
            previous = p;
        }
    }
    return result;
}

} // namespace square_wave
