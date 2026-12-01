#include "core/Game.h"

#include <memory>

#ifdef PLATFORM_WEB
#include <emscripten/emscripten.h>

namespace {
void frameCallback(void* game) { static_cast<square_wave::Game*>(game)->frame(); }
} // namespace
#endif

int main() {
    auto game = std::make_unique<square_wave::Game>();
#ifdef PLATFORM_WEB
    // 浏览器接管主循环，main 不会返回；把所有权交给浏览器的主循环。
    emscripten_set_main_loop_arg(frameCallback, game.release(), 0, 1);
#else
    while (game->running()) game->frame();
#endif
    return 0;
}
