#include "core/MenuScene.h"

#include "core/CharacterScene.h"
#include "core/Game.h"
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
            names_.push_back("（缺失）");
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
        game_.changeScene(std::make_unique<CharacterScene>(game_, selected_, names_[static_cast<std::size_t>(selected_)]));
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
    textCentered("方波", cx + 2, 112, 64, withAlpha(kCyan, 0.35f * pulse));
    EndBlendMode();
    textCentered("方波", cx, 110, 64, kText);
    textCentered("黑暗中的雷达潜行游戏", cx, 186, 20, kDim);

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
        drawText(label.c_str(), static_cast<int>(box.x) + 18, y + 13, 20, selected ? kText : kDim);

        const int best = game_.save().best(i);
        std::string record = "暂无记录";
        if (best >= 0) record = std::string("最佳 ") + rankFor(i, best) + "  （" + std::to_string(best) + "）";
        textRight(record.c_str(), static_cast<int>(box.x + box.width) - 18, y + 15, 16,
                  best >= 0 ? kGold : withAlpha(kDim, 0.7f));
    }

    const int helpY = 438;
    textCentered("在黑暗中收集 3 块碎片，然后抵达出口。", cx, helpY, 18, kText);
    textCentered("每次扫描会照亮射线碰到的第一面墙，也会把你的位置暴露给猎手。", cx, helpY + 26, 16, kDim);
    textCentered("墙体每 15 回合移动一次；守卫发现你后会拉响警报。", cx, helpY + 48, 16, kDim);

    textCentered("↑/↓ 选择关卡    回车 选择角色", cx, 548, 20, withAlpha(kCyan, 0.85f));
    textCentered("游戏内：方向键/WASD 移动  空格 扫描  Q 等待  1-3 装备  H 帮助", cx, 582, 16,
                 kDim);
#ifndef PLATFORM_WEB
    textCentered("Esc 退出", cx, 610, 16, withAlpha(kDim, 0.7f));
#endif
    if (!error_.empty()) textCentered(error_.c_str(), cx, 626, 14, kRed);
}

} // namespace square_wave
