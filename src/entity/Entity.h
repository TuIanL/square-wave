#pragma once

#include "common/Types.h"
#include "entity/WorldView.h"

#include <string>

namespace square_wave {

enum class MonsterState { Idle, Chase, Search, Patrol, Alert, Stunned };

// 所有实体的抽象基类。World 用 std::vector<std::unique_ptr<Entity>> 持有怪物，
// 每回合统一调用 update()，具体行为由派生类决定（运行时多态）。
class Entity {
public:
    explicit Entity(Vec2i position) : position_(position) {}
    virtual ~Entity() = default; // 经基类指针销毁派生类对象时必须是虚析构

    Entity(const Entity&) = delete;
    Entity& operator=(const Entity&) = delete;

    virtual void update(const WorldView& world) = 0;
    virtual void onNoise(const NoiseEvent& /*noise*/) {}
    virtual std::string kindName() const = 0;
    virtual MonsterState state() const { return isStunned() ? MonsterState::Stunned : MonsterState::Idle; }
    // 本回合是否发现了玩家（守卫重写）。
    virtual bool raisedAlarm() const { return false; }
    // 撞到玩家之后的反应（猎手被弹开，守卫发呆）。farCell 是 World 挑好的远处空地。
    virtual void onCollideWithPlayer(Vec2i /*farCell*/) {}

    Vec2i position() const { return position_; }
    void setPosition(Vec2i p) { position_ = p; }

    void stun(int turns) {
        if (turns > stunTurns_) stunTurns_ = turns;
    }
    bool isStunned() const { return stunTurns_ > 0; }
    int stunTurns() const { return stunTurns_; }

protected:
    // 本回合如果在眩晕中，消耗一次并返回 true（跳过行动）。
    bool consumeStun() {
        if (stunTurns_ <= 0) return false;
        --stunTurns_;
        return true;
    }

    Vec2i position_;

private:
    int stunTurns_ = 0;
};

} // namespace square_wave
