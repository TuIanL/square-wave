#include "entity/Hunter.h"

#include "common/Config.h"
#include "entity/Pathfinder.h"

#include <algorithm>
#include <vector>

namespace square_wave {

HunterMood hunterMoodAtTurn(int turn) {
    if (turn >= Config::hunterFuriousTurn) return HunterMood::Furious;
    if (turn >= Config::hunterAngryTurn) return HunterMood::Angry;
    return HunterMood::Calm;
}

int trapControlTurns(HunterMood mood) {
    switch (mood) {
    case HunterMood::Calm: return 3;
    case HunterMood::Angry: return 1;
    case HunterMood::Furious: return 0;
    }
    return 0;
}

Hunter::Hunter(Vec2i position) : Entity(position) { ++liveCount_; }
Hunter::~Hunter() { --liveCount_; }

MonsterState Hunter::state() const { return isStunned() ? MonsterState::Stunned : state_; }

void Hunter::onNoise(const NoiseEvent& noise) {
    if (!noise.reaches(position_)) return;
    target_ = noise.position;
    state_ = MonsterState::Chase;
}

void Hunter::onCollideWithPlayer(Vec2i farCell) {
    position_ = farCell;
    resetToIdle();
}

void Hunter::resetToIdle() {
    state_ = MonsterState::Idle;
    searchTurns_ = 0;
}

bool Hunter::wander(const WorldView& world, Vec2i anchor, int maxDistance) {
    std::vector<Vec2i> options;
    for (Direction d : kAllDirections) {
        const Vec2i n = position_ + toVec(d);
        if (world.isWall(n)) continue;
        if (maxDistance >= 0 && manhattan(n, anchor) > maxDistance) continue;
        options.push_back(n);
    }
    if (options.empty()) return false;
    position_ = options[static_cast<std::size_t>(world.randomInt(0, static_cast<int>(options.size()) - 1))];
    return true;
}

void Hunter::update(const WorldView& world) {
    if (startTurn(world, HunterMood::Calm) > 0) moveOneStep(world);
}

int Hunter::startTurn(const WorldView& world, HunterMood mood) {
    if (trapRevealTurns_ > 0) --trapRevealTurns_;
    if (consumeStun()) return 0;
    if (mood == HunterMood::Furious) return 2;
    if (mood == HunterMood::Angry) return 1;
    return world.randomInt(0, 99) < Config::hunterCalmMovePercent ? 1 : 0;
}

void Hunter::revealFromTrap(int controlTurns) {
    stun(controlTurns);
    trapRevealTurns_ = std::max(trapRevealTurns_, controlTurns + 1);
}

void Hunter::moveOneStep(const WorldView& world) {
    switch (state_) {
    case MonsterState::Chase: {
        const auto step = Pathfinder::nextStep(world, position_, target_);
        if (step) position_ = *step;
        if (step && position_ != target_) break;
        state_ = MonsterState::Search;
        searchTurns_ = Config::hunterSearchTurns;
        if (!step) wander(world, position_, -1);
        break;
    }
    case MonsterState::Search:
        if (!wander(world, target_, 3)) wander(world, position_, -1);
        if (--searchTurns_ <= 0) state_ = MonsterState::Idle;
        break;
    default:
        wander(world, position_, -1);
        break;
    }
}

} // namespace square_wave
