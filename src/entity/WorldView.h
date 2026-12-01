#pragma once

#include "common/Vec2i.h"

namespace square_wave {

// 实体能看到的“世界”：只读查询。故意不提供玩家坐标——
// 猎手只能靠噪声、守卫只能靠视线发现玩家，潜行玩法才成立。
class WorldView {
public:
    virtual ~WorldView() = default;
    virtual bool contains(Vec2i p) const = 0;
    virtual bool isWall(Vec2i p) const = 0;
    virtual bool canSeePlayer(Vec2i origin, Direction facing, int range) const = 0;
    // [lo, hi] 区间内的随机整数（由 World 持有随机数引擎，保证可复现）。
    virtual int randomInt(int lo, int hi) const = 0;
};

} // namespace square_wave
