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
        bool isTrap() const { return mod == nullptr; }
    };

    explicit Player(Vec2i position, int hp = Config::startingHp) : Entity(position), hp_(hp) {}

    void update(const WorldView& /*world*/) override {}
    std::string kindName() const override { return "玩家"; }

    int hp() const { return hp_; }
    bool takeDamage(int damage);
    bool isDead() const { return hp_ <= 0; }

    int fragments() const { return fragments_; }
    bool addFragment();
    int trapCount() const;
    bool useTrap();
    virtual CharacterProgress progress() const { return {}; }
    virtual int soloTurns() const { return 0; }
    virtual void finishSoloTurn() {}

    // 道具栏满了返回 false，插件留在地上。
    bool addMod(std::unique_ptr<PulseMod> mod);
    // 切换某个插件的装备状态，不消耗回合。
    bool toggleArmed(std::size_t slot);
    const std::vector<Slot>& slots() const { return slots_; }

    // 扫描时：所有已装备的插件依次改写 PulseSpec 并扣一次次数，用完的自动移除。
    void applyArmedMods(PulseSpec& pulse);

protected:
    bool addTrap();
    virtual bool onFatalDamage() { return false; }
    virtual bool onFragmentCollected() { return false; }

private:
    int hp_;
    int fragments_ = 0;
    std::vector<Slot> slots_;
};

class Survivor final : public Player {
public:
    Survivor(Vec2i position, CharacterProgress progress);
    std::string kindName() const override { return "逃生者"; }
    CharacterProgress progress() const override;
    int soloTurns() const override { return soloTurns_; }
    void finishSoloTurn() override { if (soloTurns_ > 0) --soloTurns_; }

protected:
    bool onFatalDamage() override;

private:
    bool rescueUsed_;
    int soloTurns_;
};

class DemonHunter final : public Player {
public:
    DemonHunter(Vec2i position, CharacterProgress progress);
    std::string kindName() const override { return "猎魔人"; }
    CharacterProgress progress() const override;

protected:
    bool onFragmentCollected() override { return addTrap(); }
};

std::unique_ptr<Player> makeCharacter(Vec2i position, CharacterProgress progress);

} // namespace square_wave
