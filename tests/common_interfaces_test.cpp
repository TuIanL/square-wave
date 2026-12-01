#include "common/CoreInterfaces.h"

#include <type_traits>

using namespace square_wave;

static_assert(Vec2i{2, 3} + Vec2i{1, -1} == Vec2i{3, 2});
static_assert(Vec2i{2, 3} - Vec2i{1, -1} == Vec2i{1, 4});
static_assert(std::is_abstract_v<Entity> && std::has_virtual_destructor_v<Entity>);
static_assert(std::is_abstract_v<PulseMod> && std::has_virtual_destructor_v<PulseMod>);
static_assert(std::is_abstract_v<Scene> && std::has_virtual_destructor_v<Scene>);
static_assert(std::is_base_of_v<WorldView, World>);

int main() {
    const PulseSpec pulse;
    const Action action;
    return pulse.noisy && pulse.radius == Config::pulseRadius &&
                   action.type == ActionType::Wait
               ? 0
               : 1;
}
