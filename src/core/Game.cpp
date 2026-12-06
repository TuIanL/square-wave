#include "core/Game.h"

#include "core/MenuScene.h"
#include "core/Renderer.h"

#include <raylib.h>

namespace square_wave {

namespace {

std::string findAssetDir() {
#ifdef PLATFORM_WEB
    return "/assets/";
#else
    const std::string besideExe = std::string(GetApplicationDirectory()) + "assets/";
    if (DirectoryExists(besideExe.c_str())) return besideExe;
    return "assets/";
#endif
}

std::string savePath() {
#ifdef PLATFORM_WEB
    return {};
#else
    return std::string(GetApplicationDirectory()) + "save.txt";
#endif
}

} // namespace

WindowContext::WindowContext(int width, int height, const char* title) {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(width, height, title);
    SetExitKey(KEY_NULL); // Esc 由场景自己处理
    SetTargetFPS(60);
}

WindowContext::~WindowContext() { CloseWindow(); }

Game::Game()
    : window_(gfx::kScreenWidth, gfx::kScreenHeight, "方波"),
      assetDir_(findAssetDir()),
      font_(assetDir_),
      save_(savePath()) {
    scene_ = std::make_unique<MenuScene>(*this);
}

Game::~Game() = default;

bool Game::running() const { return !quit_ && !WindowShouldClose(); }

std::string Game::levelPath(int index) const {
    return assetDir_ + "levels/level" + std::to_string(index + 1) + ".txt";
}

void Game::frame() {
    const float dt = GetFrameTime();
    time_ += dt;
    scene_->update(dt);

    BeginDrawing();
    ClearBackground(gfx::kBackground);
    scene_->render();
    EndDrawing();

    if (pending_) scene_ = std::move(pending_);
}

} // namespace square_wave
