#include "entity/Player.h"

#include <algorithm>

namespace square_wave {

bool Player::takeDamage(int damage) {
    if (damage <= 0 || isDead()) return false;
    if (damage < hp_) {
        hp_ -= damage;
        return false;
    }
    const bool rescued = onFatalDamage();
    hp_ = rescued ? 1 : 0;
    return rescued;
}

bool Player::addFragment() {
    ++fragments_;
    return onFragmentCollected();
}

int Player::trapCount() const {
    return static_cast<int>(std::count_if(slots_.begin(), slots_.end(), [](const Slot& s) { return s.isTrap(); }));
}

bool Player::addTrap() {
    if (trapCount() >= Config::trapCapacity || slots_.size() >= Config::inventorySlots) return false;
    slots_.push_back({});
    return true;
}

bool Player::useTrap() {
    const auto trap = std::find_if(slots_.begin(), slots_.end(), [](const Slot& s) { return s.isTrap(); });
    if (trap == slots_.end()) return false;
    slots_.erase(trap);
    return true;
}

bool Player::addMod(std::unique_ptr<PulseMod> mod) {
    if (!mod || static_cast<int>(slots_.size()) >= Config::inventorySlots) return false;
    slots_.push_back({std::move(mod), false});
    return true;
}

bool Player::toggleArmed(std::size_t slot) {
    if (slot >= slots_.size() || slots_[slot].isTrap()) return false;
    slots_[slot].armed = !slots_[slot].armed;
    return true;
}

void Player::applyArmedMods(PulseSpec& pulse) {
    for (Slot& s : slots_) {
        if (s.isTrap() || !s.armed) continue;
        s.mod->onCast(pulse); // 虚函数调用：不需要知道具体是哪种插件
        s.mod->consume();
    }
    slots_.erase(std::remove_if(slots_.begin(), slots_.end(),
                                [](const Slot& s) { return !s.isTrap() && s.mod->charges() <= 0; }),
                 slots_.end());
}

Survivor::Survivor(Vec2i position, CharacterProgress progress)
    : Player(position, progress.soloTurns > 0 ? 1 : Config::startingHp), rescueUsed_(progress.rescueUsed),
      soloTurns_(std::clamp(progress.soloTurns, 0, Config::survivorSoloTurns)) {}

CharacterProgress Survivor::progress() const {
    return {CharacterKind::Survivor, rescueUsed_, soloTurns_, 0};
}

bool Survivor::onFatalDamage() {
    if (rescueUsed_) return false;
    rescueUsed_ = true;
    soloTurns_ = Config::survivorSoloTurns;
    return true;
}

DemonHunter::DemonHunter(Vec2i position, CharacterProgress progress) : Player(position) {
    for (int i = 0; i < std::clamp(progress.traps, 0, Config::trapCapacity); ++i) addTrap();
}

CharacterProgress DemonHunter::progress() const {
    return {CharacterKind::DemonHunter, false, 0, trapCount()};
}

std::unique_ptr<Player> makeCharacter(Vec2i position, CharacterProgress progress) {
    if (progress.kind == CharacterKind::DemonHunter) return std::make_unique<DemonHunter>(position, progress);
    return std::make_unique<Survivor>(position, progress);
}

} // namespace square_wave
