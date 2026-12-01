#pragma once

#include "entity/Entity.h"
#include "world/PulseMod.h"

#include <memory>
#include <vector>

namespace square_wave {

// 玩家的动作由 World 根据输入执行，所以 update() 什么也不做。
class Player : public Entity {
public:
    struct Slot {
        std::unique_ptr<PulseMod> mod;
        bool armed = false; // 装备后在下一次扫描时生效
    };

    explicit Player(Vec2i position) : Entity(position) {}

    void update(const WorldView& /*world*/) override {}
    std::string kindName() const override { return "Player"; }

    int hp() const { return hp_; }
    void takeDamage(int damage) { hp_ = damage >= hp_ ? 0 : hp_ - damage; }
    bool isDead() const { return hp_ <= 0; }

    int fragments() const { return fragments_; }
    void addFragment() { ++fragments_; }

    // 道具栏满了返回 false，插件留在地上。
    bool addMod(std::unique_ptr<PulseMod> mod);
    // 切换某个插件的装备状态，不消耗回合。
    bool toggleArmed(std::size_t slot);
    const std::vector<Slot>& slots() const { return slots_; }

    // 扫描时：所有已装备的插件依次改写 PulseSpec 并扣一次次数，用完的自动移除。
    void applyArmedMods(PulseSpec& pulse);

private:
    int hp_ = Config::startingHp;
    int fragments_ = 0;
    std::vector<Slot> slots_;
};

} // namespace square_wave
