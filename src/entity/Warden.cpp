#include "entity/Warden.h"

#include "common/Config.h"
#include "entity/Pathfinder.h"

namespace square_wave {

Warden::Warden(Vec2i position, std::vector<Vec2i> patrol) : Entity(position), patrol_(std::move(patrol)) {}

MonsterState Warden::state() const {
    if (isStunned()) return MonsterState::Stunned;
    return alarm_ ? MonsterState::Alert : MonsterState::Patrol;
}

void Warden::onCollideWithPlayer(Vec2i /*farCell*/) { stun(Config::wardenCollisionStun); }

void Warden::update(const WorldView& world) {
    alarm_ = false;
    if (consumeStun()) return;

    if (!patrol_.empty() && ++moveTimer_ >= Config::wardenMoveInterval) {
        moveTimer_ = 0;
        if (position_ == patrol_[next_]) next_ = (next_ + 1) % patrol_.size();
        if (auto step = Pathfinder::nextStep(world, position_, patrol_[next_])) {
            facing_ = directionOf(*step - position_, facing_);
            position_ = *step;
        } else {
            next_ = (next_ + 1) % patrol_.size(); // 巡逻点暂时不可达（被墙挡），跳到下一个
        }
    }

    alarm_ = world.canSeePlayer(position_, facing_, Config::wardenSightRange);
}

} // namespace square_wave
