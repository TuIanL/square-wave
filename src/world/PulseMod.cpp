#include "world/PulseMod.h"

#include "common/Config.h"

namespace square_wave {

DamageMod::DamageMod() : PulseMod(Config::damageModCharges) {}
void DamageMod::onCast(PulseSpec& pulse) const { pulse.stunTurns = Config::stunTurns; }

PierceMod::PierceMod() : PulseMod(Config::pierceModCharges) {}
void PierceMod::onCast(PulseSpec& pulse) const { pulse.pierceCount += 1; }

SilentMod::SilentMod() : PulseMod(Config::silentModCharges) {}
void SilentMod::onCast(PulseSpec& pulse) const { pulse.noisy = false; }

std::unique_ptr<PulseMod> makeMod(ItemKind kind) {
    switch (kind) {
    case ItemKind::Damage: return std::make_unique<DamageMod>();
    case ItemKind::Pierce: return std::make_unique<PierceMod>();
    case ItemKind::Silent: return std::make_unique<SilentMod>();
    }
    return nullptr;
}

} // namespace square_wave
