#include "core/MenuScene.h"

#include "core/Game.h"
#include "core/GameScene.h"
#include "core/Renderer.h"
#include "core/SaveData.h"
#include "world/LevelLoader.h"

#include <raylib.h>

#include <cmath>
#include <exception>

namespace square_wave {

MenuScene::MenuScene(Game& game, int selected) : Scene(game), selected_(selected) {
    for (int i = 0; i < Game::levelCount(); ++i) {
        try {
            names_.push_back(LevelLoader{}.load(game_.levelPath(i)).layout().name);
        } catch (const std::exception& e) {
            names_.push_back("(missing)");
            error_ = e.what();
        }
    }
}

void MenuScene::update(float /*dt*/) {
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        selected_ = (selected_ + Game::levelCount() - 1) % Game::levelCount();
        game_.sound().play(Sfx::Select);
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        selected_ = (selected_ + 1) % Game::levelCount();
        game_.sound().play(Sfx::Select);
    }
    for (int i = 0; i < Game::levelCount(); ++i) {
        if (IsKeyPressed(KEY_ONE + i)) selected_ = i;
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_KP_ENTER)) {
        try {
            game_.changeScene(std::make_unique<GameScene>(game_, selected_));
        } catch (const std::exception& e) {
            error_ = e.what();
        }
    }
#ifndef PLATFORM_WEB
    if (IsKeyPressed(KEY_ESCAPE)) game_.quit();
#endif
}

void MenuScene::render() const {
    using namespace gfx;
    const float t = game_.time();
    const int cx = kScreenWidth / 2;
    ambientWaves(t, {static_cast<float>(cx), 170.0f}, kCyan);

    // 标题：带一点呼吸感的发光
    const float pulse = 0.75f + 0.25f * std::sin(t * 2.0f);
    BeginBlendMode(BLEND_ADDITIVE);
    textCentered("SQUARE WAVE", cx + 2, 112, 64, withAlpha(kCyan, 0.35f * pulse));
    EndBlendMode();
    textCentered("SQUARE WAVE", cx, 110, 64, kText);
    textCentered("a radar stealth game in the dark", cx, 186, 20, kDim);

    const int listY = 250;
    for (int i = 0; i < Game::levelCount(); ++i) {
        const bool selected = i == selected_;
        const int y = listY + i * 58;
        const Rectangle box{static_cast<float>(cx - 260), static_cast<float>(y), 520, 46};
        if (selected) {
            DrawRectangleRec(box, withAlpha(kCyan, 0.10f));
            DrawRectangleLinesEx(box, 2, withAlpha(kCyan, 0.9f));
        } else {
            DrawRectangleLinesEx(box, 1, withAlpha(kDim, 0.5f));
        }
        const std::string label = std::to_string(i + 1) + "   " + names_[static_cast<std::size_t>(i)];
        DrawText(label.c_str(), static_cast<int>(box.x) + 18, y + 13, 20, selected ? kText : kDim);

        const int best = game_.save().best(i);
        std::string record = "no record";
        if (best >= 0) record = std::string("best ") + rankFor(i, best) + "  (" + std::to_string(best) + ")";
        textRight(record.c_str(), static_cast<int>(box.x + box.width) - 18, y + 15, 16,
                  best >= 0 ? kGold : withAlpha(kDim, 0.7f));
    }

    const int helpY = 438;
    textCentered("Recover 3 fragments in the dark, then reach the exit.", cx, helpY, 18, kText);
    textCentered("Every scan lights the first wall each ray hits - and tells the hunters where you are.", cx,
                 helpY + 26, 16, kDim);
    textCentered("Walls shift every 15 turns. Wardens patrol and raise the alarm if they see you.", cx,
                 helpY + 48, 16, kDim);

    textCentered("UP/DOWN choose    ENTER start", cx, 548, 20, withAlpha(kCyan, 0.85f));
    textCentered("in game:  WASD/ARROWS move   SPACE scan   Q wait   1-3 arm module   H help", cx, 582, 16,
                 kDim);
#ifndef PLATFORM_WEB
    textCentered("ESC quit", cx, 610, 16, withAlpha(kDim, 0.7f));
#endif
    if (!error_.empty()) textCentered(error_.c_str(), cx, 626, 14, kRed);
}

} // namespace square_wave
