#pragma once

#include "entity/Entity.h"

namespace square_wave {

HunterMood hunterMoodAtTurn(int turn);
int trapControlTurns(HunterMood mood);

// 猎手：听到噪声后用 BFS 奔向最后已知位置；到达后在附近搜索几回合，再回到闲逛。
class Hunter : public Entity {
public:
    explicit Hunter(Vec2i position);
    ~Hunter() override;

    void update(const WorldView& world) override;
    int startTurn(const WorldView& world, HunterMood mood);
    void moveOneStep(const WorldView& world);
    void revealFromTrap(int controlTurns);
    bool visibleFromTrap() const { return trapRevealTurns_ > 0; }
    void onNoise(const NoiseEvent& noise) override;
    std::string kindName() const override { return "猎手"; }
    MonsterState state() const override;
    void onCollideWithPlayer(Vec2i farCell) override; // 被弹到远处并忘掉目标

    void resetToIdle();
    bool hasTarget() const { return state_ == MonsterState::Chase; }
    Vec2i target() const { return target_; }

    // 当前存活的猎手数量：用来验证经基类指针销毁时派生类析构函数被正确调用。
    static int liveCount() { return liveCount_; }

private:
    bool wander(const WorldView& world, Vec2i anchor, int maxDistance);

    MonsterState state_ = MonsterState::Idle;
    Vec2i target_;
    int searchTurns_ = 0;
    int trapRevealTurns_ = 0;

    static inline int liveCount_ = 0;
};

} // namespace square_wave
