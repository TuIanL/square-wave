#pragma once

#include "entity/Entity.h"

#include <vector>

namespace square_wave {

// 守卫：按巡逻点顺序循环移动（每 2 回合一格），前方 3 格直线视野。
// 看到玩家就拉响警报，由 World 读取 raisedAlarm() 并把玩家位置广播给所有猎手。
class Warden : public Entity {
public:
    Warden(Vec2i position, std::vector<Vec2i> patrol);

    void update(const WorldView& world) override;
    std::string kindName() const override { return "Warden"; }
    MonsterState state() const override;

    bool raisedAlarm() const override { return alarm_; }
    void onCollideWithPlayer(Vec2i /*farCell*/) override;

    Direction facing() const { return facing_; }
    const std::vector<Vec2i>& patrol() const { return patrol_; }

private:
    std::vector<Vec2i> patrol_;
    std::size_t next_ = 0;
    int moveTimer_ = 0;
    Direction facing_ = Direction::Down;
    bool alarm_ = false;
};

} // namespace square_wave
