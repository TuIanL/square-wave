#include "core/CharacterScene.h"

#include "core/Game.h"
#include "core/GameScene.h"
#include "core/MenuScene.h"
#include "core/Renderer.h"

#include <exception>
#include <utility>

namespace square_wave {

CharacterScene::CharacterScene(Game& game, int level, std::string levelName)
    : Scene(game), level_(level), levelName_(std::move(levelName)) {}

void CharacterScene::update(float /*dt*/) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        game_.changeScene(std::make_unique<MenuScene>(game_, level_));
        return;
    }
    const auto before = selected_;
    if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT)) selected_ = CharacterKind::Survivor;
    if (IsKeyPressed(KEY_B) || IsKeyPressed(KEY_RIGHT)) selected_ = CharacterKind::DemonHunter;
    if (selected_ != before) game_.sound().play(Sfx::Select);

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_KP_ENTER)) {
        try {
            game_.changeScene(std::make_unique<GameScene>(game_, level_, CharacterProgress{selected_}));
        } catch (const std::exception& e) {
            error_ = e.what();
        }
    }
}

void CharacterScene::render() const {
    using namespace gfx;
    constexpr int cx = kScreenWidth / 2;
    ambientWaves(game_.time(), {static_cast<float>(cx), 230.0f}, kCyan);
    textCentered("选择角色", cx, 80, 42, kText);
    const std::string level = "第 " + std::to_string(level_ + 1) + " 关  ·  " + levelName_;
    textCentered(level.c_str(), cx, 145, 20, kDim);

    auto card = [&](int x, CharacterKind kind, Color color, const char* title, const char* skill,
                    const char* first, const char* second, const char* third) {
        const bool selected = selected_ == kind;
        const Rectangle box{static_cast<float>(x), 216, 300, 220};
        DrawRectangleRec(box, kPanel);
        DrawRectangleLinesEx(box, selected ? 3.0f : 1.0f, withAlpha(color, selected ? 1.0f : 0.4f));
        drawText(title, x + 23, 243, 29, selected ? color : kText);
        drawText(skill, x + 23, 296, 19, color);
        drawText(first, x + 23, 333, 17, kText);
        drawText(second, x + 23, 361, 17, kText);
        drawText(third, x + 23, 389, 17, kText);
    };
    card(88, CharacterKind::Survivor, kCyan, "A  逃生者", "被动 · 保命",
         "致命伤后留下 1 点生命。", "独行 3 次，敌人和移墙暂停。", "每趟闯关只能触发一次。");
    card(412, CharacterKind::DemonHunter, kGold, "B  猎魔人", "主动 · 陷阱",
         "每收集一块碎片可获得陷阱。", "最多存两个，每个占一格装备栏。", "按 O 在脚下放置陷阱。");

    textCentered("←/→ 或 A/B 选择    回车 开始    Esc 返回", cx, 505, 20, kCyan);
    if (!error_.empty()) textCentered(error_.c_str(), cx, 557, 15, kRed);
}

} // namespace square_wave
