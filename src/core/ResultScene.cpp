#include "core/ResultScene.h"

#include "core/Game.h"
#include "core/GameScene.h"
#include "core/MenuScene.h"
#include "core/Renderer.h"
#include "core/SaveData.h"

#include <raylib.h>

#include <cstdio>

namespace square_wave {

ResultScene::ResultScene(Game& game, Stats stats) : Scene(game), stats_(std::move(stats)) {
    score_ = scoreFor(stats_.turns, stats_.scans);
    if (stats_.won) {
        rank_ = rankFor(stats_.level, score_);
        newBest_ = game_.save().submit(stats_.level, score_);
    }
}

void ResultScene::update(float /*dt*/) {
    const bool hasNext = stats_.won && stats_.level + 1 < Game::levelCount();
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_KP_ENTER)) {
        game_.changeScene(std::make_unique<GameScene>(game_, hasNext ? stats_.level + 1 : stats_.level));
    } else if (IsKeyPressed(KEY_R)) {
        game_.changeScene(std::make_unique<GameScene>(game_, stats_.level));
    } else if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_M)) {
        game_.changeScene(std::make_unique<MenuScene>(game_, stats_.level));
    }
}

void ResultScene::render() const {
    using namespace gfx;
    const int cx = kScreenWidth / 2;
    const Color accent = stats_.won ? kGreen : kRed;
    ambientWaves(game_.time(), {static_cast<float>(cx), 250.0f}, accent);

    textCentered(stats_.won ? "ESCAPED" : "CAUGHT IN THE DARK", cx, 80, 52, accent);
    char buf[96];
    std::snprintf(buf, sizeof buf, "LEVEL %d  -  %s", stats_.level + 1, stats_.levelName.c_str());
    textCentered(buf, cx, 146, 20, kDim);

    if (stats_.won) {
        const char rank[2] = {rank_, '\0'};
        textCentered(rank, cx, 196, 110, kGold);
        if (newBest_) textCentered("NEW BEST!", cx, 316, 20, kGold);
    } else {
        textCentered("The hunters found you.", cx, 230, 24, kText);
    }

    const int statsY = 360;
    std::snprintf(buf, sizeof buf, "TURNS %d      SCANS %d      HP LEFT %d", stats_.turns, stats_.scans, stats_.hp);
    textCentered(buf, cx, statsY, 20, kText);
    if (stats_.won) {
        std::snprintf(buf, sizeof buf, "SCORE %d   (turns + 2 x scans, lower is better)", score_);
        textCentered(buf, cx, statsY + 32, 16, kDim);
    }

    const bool hasNext = stats_.won && stats_.level + 1 < Game::levelCount();
    const char* primary = hasNext ? "ENTER  next level" : "ENTER  try again";
    textCentered(primary, cx, 480, 22, withAlpha(kCyan, 0.9f));
    textCentered("R  retry      ESC  menu", cx, 516, 18, kDim);
}

} // namespace square_wave
