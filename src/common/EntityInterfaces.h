#pragma once

#include "common/Types.h"

#include <memory>

namespace square_wave {

class PulseMod;

class WorldView {
public:
    virtual ~WorldView() = default;
    virtual bool contains(Vec2i position) const = 0;
    virtual bool isWall(Vec2i position) const = 0;
    virtual bool canSeePlayer(Vec2i origin, Direction direction, int range) const = 0;
};

class Entity {
public:
    virtual ~Entity() = default;
    virtual Vec2i position() const = 0;
    virtual void update(const WorldView& world) = 0;
    virtual void onNoise(const NoiseEvent& noise) = 0;
    virtual void stun(int turns) = 0;
};

class Player : public Entity {
public:
    virtual void moveTo(Vec2i position) = 0;
    virtual int hp() const = 0;
    virtual void takeDamage(int damage) = 0;
    virtual bool equip(std::unique_ptr<PulseMod> mod) = 0;
};

class Hunter;
class Warden;

class TurnManager {
public:
    int turn() const;
    void advance();
    bool shouldShiftWalls() const;
    bool shouldWarnOfWallShift() const;

private:
    int turn_ = 0;
};

}
