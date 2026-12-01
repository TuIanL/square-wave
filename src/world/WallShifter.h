#pragma once

#include "world/Level.h"

#include <random>
#include <vector>

namespace square_wave {

// 每 15 回合移动一次可移动墙。移完用 BFS 检查玩家到所有目标（剩余碎片、出口）是否仍然连通，
// 不连通就把这次的全部移动撤销。只保证地图不把路堵死，不保证在怪物追捕下一定能通关。
class WallShifter {
public:
    // blocked：不能被墙压住的格子（实体、碎片、道具、巡逻点等）。返回是否真的移动了墙。
    bool shift(Level& level, Vec2i player, const std::vector<Vec2i>& blocked,
               const std::vector<Vec2i>& targets, std::mt19937& random) const;

    // 出口格子当作可通行（锁着的出口也一样）。
    static bool allReachable(const Level& level, Vec2i from, const std::vector<Vec2i>& targets);
};

} // namespace square_wave
