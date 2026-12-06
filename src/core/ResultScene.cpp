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
        game_.changeScene(std::make_unique<GameScene>(game_, hasNext ? stats_.level + 1 : stats_.level,
                                                     hasNext ? stats_.nextLevel : stats_.levelEntry));
    } else if (IsKeyPressed(KEY_R)) {
        game_.changeScene(std::make_unique<GameScene>(game_, stats_.level, stats_.levelEntry));
    } else if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_M)) {
        game_.changeScene(std::make_unique<MenuScene>(game_, stats_.level));
    }
}

void ResultScene::render() const {
    using namespace gfx;
    const int cx = kScreenWidth / 2;
    const Color accent = stats_.won ? kGreen : kRed;
    ambientWaves(game_.time(), {static_cast<float>(cx), 250.0f}, accent);

    textCentered(stats_.won ? "成功逃脱" : "被困在黑暗中", cx, 80, 52, accent);
    char buf[96];
    std::snprintf(buf, sizeof buf, "第 %d 关  ·  %s", stats_.level + 1, stats_.levelName.c_str());
    textCentered(buf, cx, 146, 20, kDim);

    if (stats_.won) {
        const char rank[2] = {rank_, '\0'};
        textCentered(rank, cx, 196, 110, kGold);
        if (newBest_) textCentered("新纪录！", cx, 316, 20, kGold);
    } else {
        textCentered("猎手找到了你。", cx, 230, 24, kText);
    }

    const int statsY = 360;
    std::snprintf(buf, sizeof buf, "回合 %d      扫描 %d      剩余生命 %d", stats_.turns, stats_.scans, stats_.hp);
    textCentered(buf, cx, statsY, 20, kText);
    if (stats_.won) {
        std::snprintf(buf, sizeof buf, "分数 %d   （回合数 + 2 × 扫描次数，越低越好）", score_);
        textCentered(buf, cx, statsY + 32, 16, kDim);
    }

    const bool hasNext = stats_.won && stats_.level + 1 < Game::levelCount();
    const char* primary = hasNext ? "回车  进入下一关" : "回车  再试一次";
    textCentered(primary, cx, 480, 22, withAlpha(kCyan, 0.9f));
    textCentered("R  重试      Esc  菜单", cx, 516, 18, kDim);
}

} // namespace square_wave
