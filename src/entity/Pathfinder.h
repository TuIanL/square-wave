#pragma once

#include "entity/WorldView.h"

#include <optional>

namespace square_wave {

// 4 方向 BFS。返回从 from 走向 to 的第一步落点；不可达或已到达时返回空。
class Pathfinder {
public:
    static std::optional<Vec2i> nextStep(const WorldView& world, Vec2i from, Vec2i to);
    static int distance(const WorldView& world, Vec2i from, Vec2i to); // 不可达返回 -1
};

} // namespace square_wave
