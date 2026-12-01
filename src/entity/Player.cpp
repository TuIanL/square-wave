#include "entity/Player.h"

#include <algorithm>

namespace square_wave {

bool Player::addMod(std::unique_ptr<PulseMod> mod) {
    if (!mod || static_cast<int>(slots_.size()) >= Config::inventorySlots) return false;
    slots_.push_back({std::move(mod), false});
    return true;
}

bool Player::toggleArmed(std::size_t slot) {
    if (slot >= slots_.size()) return false;
    slots_[slot].armed = !slots_[slot].armed;
    return true;
}

void Player::applyArmedMods(PulseSpec& pulse) {
    for (Slot& s : slots_) {
        if (!s.armed) continue;
        s.mod->onCast(pulse); // 虚函数调用：不需要知道具体是哪种插件
        s.mod->consume();
    }
    slots_.erase(std::remove_if(slots_.begin(), slots_.end(),
                                [](const Slot& s) { return s.mod->charges() <= 0; }),
                 slots_.end());
}

} // namespace square_wave
