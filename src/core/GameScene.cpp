#include "core/GameScene.h"

#include "core/Game.h"
#include "core/MenuScene.h"
#include "core/Renderer.h"
#include "core/ResultScene.h"
#include "entity/Hunter.h"
#include "entity/Warden.h"
#include "world/LevelLoader.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>

namespace square_wave {

namespace {

using namespace gfx;

constexpr float kPulseDuration = 0.45f;
constexpr float kEndDelay = 1.6f;

const char* moodName(HunterMood mood) {
    switch (mood) {
    case HunterMood::Calm: return "平静";
    case HunterMood::Angry: return "生气";
    case HunterMood::Furious: return "暴怒";
    }
    return "";
}

void drawMonsterIcon(Vector2 center, bool warden, Color color) {
    if (warden) {
        squareRing(center, 9.0f, 2.0f, color);
    } else {
        DrawCircleV(center, 5.0f, color);
        DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), 9.0f, color);
    }
}

Color modColor(ItemKind kind) {
    switch (kind) {
    case ItemKind::Damage: return kRed;
    case ItemKind::Pierce: return kText;
    case ItemKind::Silent: return kViolet;
    }
    return kText;
}

const char* modLetter(ItemKind kind) {
    switch (kind) {
    case ItemKind::Damage: return "晕";
    case ItemKind::Pierce: return "穿";
    case ItemKind::Silent: return "静";
    }
    return "？";
}

bool pressed(int key) { return IsKeyPressed(key) || IsKeyPressedRepeat(key); }

} // namespace

GameScene::GameScene(Game& game, int levelIndex, CharacterProgress progress)
    : Scene(game),
      levelIndex_(levelIndex),
      levelEntry_(progress),
      world_(std::make_unique<World>(LevelLoader{}.load(game.levelPath(levelIndex)), std::random_device{}(), progress)) {
    setMessage("在黑暗中寻找 3 块碎片。按空格键扫描。", kText);
}

void GameScene::setMessage(const std::string& text, Color color) {
    message_ = text;
    messageColor_ = color;
    messageAge_ = 0.0f;
}

void GameScene::update(float dt) {
    pulseAge_ += dt;
    bumpAge_ += dt;
    introTime_ += dt;
    messageAge_ += dt;
    shake_ = std::max(0.0f, shake_ - dt);
    hurtFlash_ = std::max(0.0f, hurtFlash_ - dt * 1.6f);
    alarmFlash_ = std::max(0.0f, alarmFlash_ - dt * 1.2f);
    shiftFlash_ = std::max(0.0f, shiftFlash_ - dt * 1.4f);

    if (world_->status() != GameStatus::Playing) {
        endTimer_ += dt;
        const bool skip = endTimer_ > 0.4f && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE));
        if (endTimer_ >= kEndDelay || skip) {
            ResultScene::Stats stats;
            stats.level = levelIndex_;
            stats.levelName = world_->level().layout().name;
            stats.won = world_->status() == GameStatus::Won;
            stats.turns = world_->turn();
            stats.scans = world_->scans();
            stats.hp = world_->player().hp();
            stats.levelEntry = levelEntry_;
            stats.nextLevel = world_->player().progress();
            game_.changeScene(std::make_unique<ResultScene>(game_, stats));
        }
        return;
    }
    handleInput();
}

void GameScene::handleInput() {
    if (IsKeyPressed(KEY_H)) showHelp_ = !showHelp_;
    if (showHelp_) {
        if (IsKeyPressed(KEY_ESCAPE)) showHelp_ = false;
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        game_.changeScene(std::make_unique<MenuScene>(game_, levelIndex_));
        return;
    }
    if (IsKeyPressed(KEY_R)) {
        game_.changeScene(std::make_unique<GameScene>(game_, levelIndex_, levelEntry_));
        return;
    }
    if (IsKeyPressed(KEY_F1)) reveal_ = !reveal_;

    if (pressed(KEY_UP) || pressed(KEY_W)) perform(Action::move(Direction::Up));
    else if (pressed(KEY_DOWN) || pressed(KEY_S)) perform(Action::move(Direction::Down));
    else if (pressed(KEY_LEFT) || pressed(KEY_A)) perform(Action::move(Direction::Left));
    else if (pressed(KEY_RIGHT) || pressed(KEY_D)) perform(Action::move(Direction::Right));
    else if (IsKeyPressed(KEY_SPACE)) perform(Action::scan());
    else if (IsKeyPressed(KEY_O) && levelEntry_.kind == CharacterKind::DemonHunter) perform(Action::placeTrap());
    else if (pressed(KEY_Q) || pressed(KEY_PERIOD)) perform(Action::wait());

    for (std::size_t i = 0; i < 3; ++i) {
        if (IsKeyPressed(KEY_ONE + static_cast<int>(i))) perform(Action::toggleMod(i));
    }
}

void GameScene::perform(const Action& action) {
    const Vec2i before = world_->player().position();
    world_->act(action);
    if (action.type == ActionType::Move) bumpCell_ = before + toVec(action.direction);
    if (action.type == ActionType::ToggleMod) game_.sound().play(Sfx::Select);
    react(world_->lastEvents());
}

void GameScene::react(const TurnEvents& e) {
    SoundBank& sfx = game_.sound();
    if (e.wallsShifted) {
        shiftFlash_ = 1.0f;
        shake_ = std::max(shake_, 0.45f);
        sfx.play(Sfx::Shift);
    }
    if (e.scanned) {
        pulseAge_ = 0.0f;
        pulseOrigin_ = world_->player().position();
        pulseColor_ = e.silentScan ? kViolet : kCyan;
        sfx.play(e.silentScan ? Sfx::SilentScan : Sfx::Scan);
    }
    if (e.bumped) {
        bumpAge_ = 0.0f;
        shake_ = std::max(shake_, 0.08f);
        sfx.play(Sfx::Bump);
    }
    if (e.pickedFragment || e.pickedItem) sfx.play(Sfx::Pickup);
    if (e.trapPlaced || e.trapTriggered) sfx.play(Sfx::Select);
    if (e.alarm) {
        alarmFlash_ = 1.0f;
        sfx.play(Sfx::Alarm);
    }
    if (e.damaged) {
        hurtFlash_ = 1.0f;
        shake_ = std::max(shake_, 0.3f);
        sfx.play(Sfx::Hurt);
    }
    if (world_->status() == GameStatus::Won) sfx.play(Sfx::Win);
    if (world_->status() == GameStatus::Lost) sfx.play(Sfx::Lose);

    if (e.message.empty()) return;
    Color color = kText;
    if (e.pickedFragment) color = kGold;
    if (e.exitOpened || world_->status() == GameStatus::Won) color = kGreen;
    if (e.wallsShifted) color = kMagenta;
    if (e.alarm) color = kOrange;
    if (e.trapPlaced || e.trapTriggered) color = kGold;
    if (e.damaged) color = kRed;
    if (e.silentScan && !e.damaged && !e.trapTriggered) color = kViolet;
    setMessage(e.message, color);
}

// ---------------------------------------------------------------- 绘制

void GameScene::render() const {
    Camera2D camera{};
    camera.zoom = 1.0f;
    if (shake_ > 0.0f) {
        const float t = game_.time();
        const float amp = shake_ * 14.0f;
        camera.offset = {std::sin(t * 91.0f) * amp, std::cos(t * 77.0f) * amp};
    }
    BeginMode2D(camera);
    drawBoard();
    EndMode2D();
    drawHud();
    drawOverlays();
    if (showHelp_) drawHelp();
}

void GameScene::drawBoard() const {
    const Level& level = world_->level();
    const Vector2 player = cellCenter(world_->player().position());

    // 雷达底纹：每格中心一个暗点，玩家周围一圈微光
    for (int y = 0; y < level.height(); ++y)
        for (int x = 0; x < level.width(); ++x) DrawCircleV(cellCenter({x, y}), 1.2f, withAlpha(kDim, 0.18f));
    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleGradient(static_cast<int>(player.x), static_cast<int>(player.y), 110.0f, withAlpha(kCyan, 0.07f),
                       withAlpha(kCyan, 0.0f));
    EndBlendMode();

    drawWalls();
    drawMarkers();
    drawPulse();
    drawPlayer();

    if (world_->shiftWarning() && world_->status() == GameStatus::Playing) {
        const float blink = 0.5f + 0.5f * std::sin(game_.time() * 10.0f);
        DrawRectangleLinesEx({2, 2, static_cast<float>(kScreenWidth) - 4, static_cast<float>(kBoardHeight) - 4}, 3,
                             withAlpha(kMagenta, 0.25f + 0.5f * blink));
    }
}

void GameScene::drawWalls() const {
    const Level& level = world_->level();
    for (int y = 0; y < level.height(); ++y) {
        for (int x = 0; x < level.width(); ++x) {
            const Vec2i p{x, y};
            const Cell& cell = level.cellAt(p);
            if (cell.tile != Tile::Wall) continue;
            float intensity = static_cast<float>(cell.flash) / static_cast<float>(Config::flashTurns);
            if (reveal_) intensity = std::max(intensity, 0.22f);
            glowRect(cellRect(p), cell.movable ? kMagenta : kCyan, intensity);
        }
    }

    // 出口：被发现后一直显示（锁着是橙色，打开后是绿色并有信标）
    if (world_->exitDiscovered() || reveal_) {
        const float t = game_.time();
        for (Vec2i exit : level.layout().exits) {
            const Rectangle r = cellRect(exit);
            const Color c = world_->exitOpen() ? kGreen : kOrange;
            const float breath = 0.65f + 0.35f * std::sin(t * 3.0f);
            DrawRectangleLinesEx({r.x + 4, r.y + 4, r.width - 8, r.height - 8}, 3, withAlpha(c, breath));
            if (world_->exitOpen()) {
                BeginBlendMode(BLEND_ADDITIVE);
                const float phase = std::fmod(t, 1.2f) / 1.2f;
                squareRing(cellCenter(exit), 10.0f + phase * 30.0f, 2.0f, withAlpha(kGreen, 1.0f - phase));
                DrawRectangleRec({r.x + 8, r.y + 8, r.width - 16, r.height - 16}, withAlpha(kGreen, 0.35f));
                EndBlendMode();
            } else {
                DrawRectangleRec({r.x + 12, r.y + 10, 8, 12}, withAlpha(kOrange, 0.8f));
            }
        }
    }
}

void GameScene::drawMarkers() const {
    for (Vec2i trap : world_->traps()) {
        const Vector2 c = cellCenter(trap);
        squareRing(c, 13.0f, 1.5f, kGold);
        diamond(c, 5.0f, kGold);
    }

    auto isFragment = [&](Vec2i p) {
        const auto& f = world_->fragments();
        return std::find(f.begin(), f.end(), p) != f.end();
    };
    auto itemAt = [&](Vec2i p) -> const ItemOnGround* {
        for (const auto& item : world_->items())
            if (item.position == p) return &item;
        return nullptr;
    };

    auto drawFragment = [&](Vec2i p, float a) {
        const Vector2 c = cellCenter(p);
        BeginBlendMode(BLEND_ADDITIVE);
        DrawCircleGradient(static_cast<int>(c.x), static_cast<int>(c.y), 18.0f, withAlpha(kGold, 0.35f * a),
                           withAlpha(kGold, 0.0f));
        EndBlendMode();
        diamond(c, 8.0f, withAlpha(kGold, a));
    };
    auto drawItem = [&](const ItemOnGround& item, float a) {
        const Vector2 c = cellCenter(item.position);
        const Color color = modColor(item.kind);
        DrawRectangleLinesEx({c.x - 8, c.y - 8, 16, 16}, 2, withAlpha(color, a));
        textCentered(modLetter(item.kind), static_cast<int>(c.x), static_cast<int>(c.y) - 5, 10, withAlpha(color, a));
    };

    // 被射线扫过的碎片、道具会闪几回合
    for (const Marker& m : world_->glints()) {
        const float a = static_cast<float>(m.turns) / static_cast<float>(Config::glintTurns);
        if (isFragment(m.position)) drawFragment(m.position, a);
        else if (const ItemOnGround* item = itemAt(m.position)) drawItem(*item, a);
    }

    // 怪物回声：扫描瞬间的位置
    const float ring = std::fmod(game_.time(), 0.8f) / 0.8f;
    for (const Marker& m : world_->echoes()) {
        const Vector2 c = cellCenter(m.position);
        const bool warden = m.kind == MarkerKind::WardenEcho;
        const Color color = warden ? kOrange : kRed;
        BeginBlendMode(BLEND_ADDITIVE);
        DrawCircleGradient(static_cast<int>(c.x), static_cast<int>(c.y), 20.0f, withAlpha(color, 0.45f),
                           withAlpha(color, 0.0f));
        EndBlendMode();
        drawMonsterIcon(c, warden, color);
        const float radius = 11.0f + ring * 7.0f;
        const Color wave = withAlpha(color, 1.0f - ring);
        if (warden) squareRing(c, radius, 1.0f, wave);
        else DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), radius, wave);
    }

    for (const auto& m : world_->monsters()) {
        const auto* hunter = dynamic_cast<const Hunter*>(m.get());
        if (!hunter || !hunter->visibleFromTrap()) continue;
        const Vector2 c = cellCenter(hunter->position());
        DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), 13.0f, kGold);
        drawMonsterIcon(c, false, kRed);
    }

    if (!reveal_) return;
    for (Vec2i f : world_->fragments()) drawFragment(f, 0.6f);
    for (const auto& item : world_->items()) drawItem(item, 0.6f);
    for (const auto& m : world_->monsters()) {
        const Vector2 c = cellCenter(m->position());
        const bool stunned = m->state() == MonsterState::Stunned;
        const auto* w = dynamic_cast<const Warden*>(m.get());
        const bool warden = w != nullptr;
        const Color color = stunned ? kViolet : (warden ? kOrange : kRed);
        drawMonsterIcon(c, warden, withAlpha(color, 0.8f));
        if (w) {
            const Vec2i d = toVec(w->facing());
            for (int i = 1; i <= Config::wardenSightRange; ++i) {
                const Vector2 s = cellCenter(m->position() + Vec2i{d.x * i, d.y * i});
                DrawCircleV(s, 3.0f, withAlpha(kOrange, 0.35f));
            }
        }
    }
}

void GameScene::drawPulse() const {
    if (bumpAge_ < 0.3f) { // 撞墙的小火花
        const float p = bumpAge_ / 0.3f;
        squareRing(cellCenter(bumpCell_), 10.0f + p * 10.0f, 2.0f, withAlpha(kText, 1.0f - p));
    }
    if (pulseAge_ >= kPulseDuration + 0.2f) return;

    const Vector2 c = cellCenter(pulseOrigin_);
    const float maxHalf = static_cast<float>(Config::pulseRadius * Config::cellPixels) + 16.0f;
    const float lead = std::clamp(pulseAge_ / kPulseDuration, 0.0f, 1.0f);

    // 波前经过的格子短暂亮一下
    BeginBlendMode(BLEND_ADDITIVE);
    for (Vec2i p : world_->lastScan().visitedCells) {
        const Vector2 pc = cellCenter(p);
        const float d = std::max(std::fabs(pc.x - c.x), std::fabs(pc.y - c.y));
        if (d > lead * maxHalf) continue;
        const float fade = 1.0f - std::clamp((lead * maxHalf - d) / 120.0f, 0.0f, 1.0f);
        const Rectangle r = cellRect(p);
        DrawRectangleRec({r.x + 3, r.y + 3, r.width - 6, r.height - 6}, withAlpha(pulseColor_, 0.10f * fade));
    }
    for (int k = 0; k < 3; ++k) {
        const float local = pulseAge_ - static_cast<float>(k) * 0.07f;
        if (local < 0.0f) continue;
        const float p = local / kPulseDuration;
        if (p > 1.0f) continue;
        squareRing(c, 8.0f + p * maxHalf, 3.0f - static_cast<float>(k), withAlpha(pulseColor_, (1.0f - p) * 0.9f));
    }
    EndBlendMode();
}

void GameScene::drawPlayer() const {
    const Vector2 c = cellCenter(world_->player().position());
    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleGradient(static_cast<int>(c.x), static_cast<int>(c.y), 26.0f, withAlpha(kText, 0.30f),
                       withAlpha(kCyan, 0.0f));
    EndBlendMode();
    DrawRectangleRec({c.x - 7, c.y - 7, 14, 14}, kText);
    DrawRectangleLinesEx({c.x - 10, c.y - 10, 20, 20}, 1, withAlpha(kCyan, 0.6f));
}

void GameScene::drawHud() const {
    const int y0 = kBoardHeight;
    DrawRectangle(0, y0, kScreenWidth, Config::hudHeight, kPanel);
    DrawLine(0, y0, kScreenWidth, y0, withAlpha(kCyan, 0.45f));

    const Player& player = world_->player();
    char buf[96];

    // 第一行：HP、碎片、回合、扫描、移墙倒计时
    const int r1 = y0 + 12;
    drawText("生命", 16, r1, 16, kDim);
    for (int i = 0; i < Config::startingHp; ++i) {
        const Rectangle box{58.0f + static_cast<float>(i) * 20.0f, static_cast<float>(r1) + 1, 14, 14};
        if (i < player.hp()) DrawRectangleRec(box, kRed);
        else DrawRectangleLinesEx(box, 1, withAlpha(kDim, 0.6f));
    }
    drawText("碎片", 128, r1, 16, kDim);
    for (int i = 0; i < Config::requiredFragments; ++i) {
        const Vector2 c{176.0f + static_cast<float>(i) * 22.0f, static_cast<float>(r1) + 8};
        if (i < player.fragments()) diamond(c, 8.0f, kGold);
        else DrawPolyLines(c, 4, 8.0f, 0.0f, withAlpha(kDim, 0.6f));
    }
    std::snprintf(buf, sizeof buf, "回合 %d", world_->turn());
    drawText(buf, 260, r1, 16, kText);
    std::snprintf(buf, sizeof buf, "扫描 %d", world_->scans());
    drawText(buf, 350, r1, 16, kText);
    const HunterMood mood = world_->hunterMood();
    const Color moodColor = mood == HunterMood::Furious ? kRed : (mood == HunterMood::Angry ? kOrange : kDim);
    std::snprintf(buf, sizeof buf, "猎手 · %s", moodName(mood));
    drawText(buf, 445, r1, 16, moodColor);
    const bool solo = player.soloTurns() > 0;
    if (solo) std::snprintf(buf, sizeof buf, "移墙暂停 · 独行 %d", player.soloTurns());
    else std::snprintf(buf, sizeof buf, "墙体移动倒计时 %d", world_->actionsUntilShift());
    const bool warn = !solo && world_->shiftWarning();
    const float blink = warn ? 0.6f + 0.4f * std::sin(game_.time() * 10.0f) : 1.0f;
    textRight(buf, kScreenWidth - 16, r1, 16, solo ? kRed : (warn ? withAlpha(kMagenta, blink) : kDim));

    // 第二行：道具栏
    const int r2 = y0 + 38;
    const auto& slots = player.slots();
    for (int i = 0; i < Config::inventorySlots; ++i) {
        const Rectangle box{16.0f + static_cast<float>(i) * 168.0f, static_cast<float>(r2), 158, 28};
        if (i < static_cast<int>(slots.size())) {
            const auto& slot = slots[static_cast<std::size_t>(i)];
            if (slot.isTrap()) {
                DrawRectangleLinesEx(box, 1.0f, withAlpha(kGold, 0.65f));
                std::snprintf(buf, sizeof buf, "%d  陷阱", i + 1);
                drawText(buf, static_cast<int>(box.x) + 8, r2 + 7, 14, kGold);
                textRight("O 放置", static_cast<int>(box.x + box.width) - 8, r2 + 8, 12, kGold);
                continue;
            }
            const Color color = modColor(slot.mod->kind());
            if (slot.armed) DrawRectangleRec(box, withAlpha(color, 0.18f));
            DrawRectangleLinesEx(box, slot.armed ? 2.0f : 1.0f, withAlpha(color, slot.armed ? 1.0f : 0.5f));
            std::snprintf(buf, sizeof buf, "%d  %s x%d", i + 1, slot.mod->name().c_str(), slot.mod->charges());
            drawText(buf, static_cast<int>(box.x) + 8, r2 + 7, 14, slot.armed ? kText : withAlpha(color, 0.85f));
            if (slot.armed) textRight("已装备", static_cast<int>(box.x + box.width) - 8, r2 + 8, 12, color);
        } else {
            DrawRectangleLinesEx(box, 1, withAlpha(kDim, 0.25f));
            std::snprintf(buf, sizeof buf, "%d  空栏", i + 1);
            drawText(buf, static_cast<int>(box.x) + 8, r2 + 7, 14, withAlpha(kDim, 0.5f));
        }
    }
    if (levelEntry_.kind == CharacterKind::Survivor) {
        drawText(player.progress().rescueUsed ? "逃生者 · 保命已用" : "逃生者 · 保命可用", 522, r2 + 7, 14,
                 solo ? kRed : kCyan);
    } else {
        drawText("猎魔人 · O 放陷阱", 522, r2 + 7, 14, kGold);
    }
    const bool open = world_->exitOpen();
    textRight(open ? "出口已开启" : "出口已锁定", kScreenWidth - 16, r2 + 7, 16, open ? kGreen : kOrange);

    // 第三行：消息 + 按键提示
    const int r3 = y0 + 78;
    const float fade = messageAge_ < 6.0f ? 1.0f : 0.45f;
    drawText(message_.c_str(), 16, r3, 15, withAlpha(messageColor_, fade));
    textRight("H 帮助  R 重开  Esc 菜单", kScreenWidth - 16, r3 + 2, 13, withAlpha(kDim, 0.8f));
}

void GameScene::drawOverlays() const {
    const float boardW = static_cast<float>(kScreenWidth);
    const float boardH = static_cast<float>(kBoardHeight);
    if (hurtFlash_ > 0.0f) {
        DrawRectangle(0, 0, kScreenWidth, kBoardHeight, withAlpha(kRed, 0.25f * hurtFlash_));
        DrawRectangleLinesEx({0, 0, boardW, boardH}, 10, withAlpha(kRed, 0.7f * hurtFlash_));
    }
    if (world_->player().soloTurns() > 0) {
        const float screenH = static_cast<float>(kScreenHeight);
        DrawRectangleLinesEx({0, 0, boardW, screenH}, 8, withAlpha(kRed, 0.80f));
        DrawRectangleLinesEx({8, 8, boardW - 16, screenH - 16}, 3, withAlpha(kRed, 0.28f));
    }
    if (alarmFlash_ > 0.0f) DrawRectangleLinesEx({0, 0, boardW, boardH}, 6, withAlpha(kOrange, alarmFlash_));
    if (shiftFlash_ > 0.0f) DrawRectangle(0, 0, kScreenWidth, kBoardHeight, withAlpha(kMagenta, 0.18f * shiftFlash_));

    if (introTime_ < 2.8f) {
        const float a = introTime_ < 2.0f ? 1.0f : 1.0f - (introTime_ - 2.0f) / 0.8f;
        char title[64];
        std::snprintf(title, sizeof title, "第 %d 关", levelIndex_ + 1);
        textCentered(title, kScreenWidth / 2, 200, 22, withAlpha(kDim, a));
        textCentered(world_->level().layout().name.c_str(), kScreenWidth / 2, 228, 40, withAlpha(kText, a));
    }

    if (reveal_) drawText("调试：显示全图（F1）", 10, 8, 14, withAlpha(kGold, 0.9f));

    if (world_->status() != GameStatus::Playing) {
        const float a = std::min(1.0f, endTimer_ / 0.6f);
        DrawRectangle(0, 0, kScreenWidth, kBoardHeight, withAlpha(kBackground, 0.65f * a));
        const bool won = world_->status() == GameStatus::Won;
        textCentered(won ? "成功逃脱" : "被抓住了", kScreenWidth / 2, 230, 56, withAlpha(won ? kGreen : kRed, a));
    }
}

void GameScene::drawHelp() const {
    DrawRectangle(0, 0, kScreenWidth, kScreenHeight, withAlpha(kBackground, 0.88f));
    constexpr int x = 90;
    constexpr int cardTop = 106;
    constexpr int cardGap = 16;
    constexpr int cardWidth = (kScreenWidth - 2 * x - cardGap) / 2;
    textCentered("玩法说明", kScreenWidth / 2, 54, 30, kText);
    auto drawEnemyCard = [&](int left, bool warden, Color color, const char* name, const char* description) {
        const Rectangle card{static_cast<float>(left), cardTop, cardWidth, 66};
        DrawRectangleRec(card, kPanel);
        DrawRectangleLinesEx(card, 1.0f, withAlpha(color, 0.55f));
        drawMonsterIcon({card.x + 30, card.y + card.height / 2}, warden, color);
        drawText(name, left + 54, cardTop + 10, 20, color);
        drawText(description, left + 54, cardTop + 38, 15, kText);
    };
    drawEnemyCard(x, false, kRed, "猎手", "追踪最近听到的噪声");
    drawEnemyCard(x + cardWidth + cardGap, true, kOrange, "守卫", "看见前方 3 格，发现你会报警");

    const char* lines[] = {
        "移动、扫描或等待都会消耗一回合，之后怪物行动。",
        "按空格键发射方形脉冲；每条射线碰到的第一面墙会亮 3 回合。",
        "怪物被扫到时会留下回声，碎片和插件也会闪光。",
        "普通扫描会把你的位置告诉所有猎手，撞墙同样会发出噪声。",
        "平静的猎手有一半概率行动；第 30 回合起每回合必动，第 90 回合起每回合走两步。",
        "主动撞上暴怒猎手扣 2 点生命；陷阱让三种状态的猎手分别停 3 / 1 / 0 回合。",
        "猎魔人按 O 放陷阱；猎手踩中后会显形，守卫不受影响。",
        "逃生者每趟可保命一次，独行 3 次，怪物和移墙暂停。",
        "青色墙固定不动；洋红色墙每 15 回合移动一次，之后应重新扫描。",
        "插件（按 1-3 装备，在下次扫描时生效）：",
        "   眩晕：使脉冲命中的怪物停顿    穿透：射线穿过一面墙",
        "   静默：扫描不会发出噪声",
        "回收 3 块碎片以解锁出口，再踩上出口；生命耗尽即失败。",
    };
    int y = cardTop + 88;
    for (const char* line : lines) {
        drawText(line, x, y, 16, kDim);
        y += 25;
    }
    textCentered("按 H 关闭", kScreenWidth / 2, y + 17, 18, withAlpha(kCyan, 0.85f));
}

} // namespace square_wave
