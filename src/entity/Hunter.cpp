#include "entity/Hunter.h"

#include "common/Config.h"
#include "entity/Pathfinder.h"

#include <vector>

namespace square_wave {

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

void Hunter::wander(const WorldView& world, Vec2i anchor, int maxDistance) {
    std::vector<Vec2i> options;
    for (Direction d : kAllDirections) {
        const Vec2i n = position_ + toVec(d);
        if (world.isWall(n)) continue;
        if (maxDistance >= 0 && manhattan(n, anchor) > maxDistance) continue;
        options.push_back(n);
    }
    if (options.empty()) return;
    position_ = options[static_cast<std::size_t>(world.randomInt(0, static_cast<int>(options.size()) - 1))];
}

void Hunter::update(const WorldView& world) {
    if (consumeStun()) return;

    switch (state_) {
    case MonsterState::Chase: {
        if (auto step = Pathfinder::nextStep(world, position_, target_)) position_ = *step;
        if (position_ == target_ || !Pathfinder::nextStep(world, position_, target_)) {
            // 到达，或者目标不可达：转入搜索
            state_ = MonsterState::Search;
            searchTurns_ = Config::hunterSearchTurns;
        }
        break;
    }
    case MonsterState::Search:
        wander(world, target_, 3);
        if (--searchTurns_ <= 0) state_ = MonsterState::Idle;
        break;
    default:
        if (world.randomInt(0, 99) < Config::hunterIdleMovePercent) wander(world, position_, -1);
        break;
    }
}

} // namespace square_wave
