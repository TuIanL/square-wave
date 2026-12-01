#pragma once

#include "common/Types.h"
#include "world/Level.h"

#include <vector>

namespace square_wave {

// 方形脉冲：以 origin 为中心、边长 2R+1 的正方形边框上每一格各是一条射线的终点（共 8R 条）。
// 每条射线用 Bresenham 逐格前进，碰到第一面墙就停（有穿透次数时穿过去继续）。
// 只计算、不修改：返回 ScanResult，由 World 决定怎么用。
class Raycaster {
public:
    ScanResult cast(const Level& level, const PulseSpec& pulse) const;

    static std::vector<Vec2i> perimeterTargets(Vec2i origin, int radius);
    // Bresenham 直线，不含起点，含终点。
    static std::vector<Vec2i> line(Vec2i from, Vec2i to);
};

} // namespace square_wave
