#pragma once

#include "common/Config.h"
#include "common/Vec2i.h"

#include <cstddef>
#include <vector>

namespace square_wave {

enum class ActionType { Move, Scan, Wait, ToggleMod, PlaceTrap };

// 玩家一次输入。Move 用 direction，ToggleMod 用 slot。
struct Action {
    ActionType type = ActionType::Wait;
    Direction direction = Direction::Up;
    std::size_t slot = 0;

    static Action move(Direction d) { return {ActionType::Move, d, 0}; }
    static Action scan() { return {ActionType::Scan, Direction::Up, 0}; }
    static Action wait() { return {ActionType::Wait, Direction::Up, 0}; }
    static Action toggleMod(std::size_t s) { return {ActionType::ToggleMod, Direction::Up, s}; }
    static Action placeTrap() { return {ActionType::PlaceTrap}; }
};

enum class CharacterKind { Survivor, DemonHunter };
enum class HunterMood { Calm, Angry, Furious };

struct CharacterProgress {
    CharacterKind kind = CharacterKind::Survivor;
    bool rescueUsed = false;
    int soloTurns = 0;
    int traps = 0;
};

// 一次扫描的参数。PulseMod 插件在发射前改写它。
struct PulseSpec {
    Vec2i origin;
    int radius = Config::pulseRadius;
    int pierceCount = 0; // 每条射线可以穿过的墙数
    int stunTurns = 0;   // >0 时射线经过的怪物被眩晕
    bool noisy = true;   // 是否暴露玩家位置
};

// 一次扫描的结果：只描述“射线碰到了什么”，不修改任何对象。
struct ScanResult {
    std::vector<Vec2i> illuminatedWalls; // 被照亮的墙（去重）
    std::vector<Vec2i> visitedCells;     // 射线经过的非墙格子（去重，不含起点）
};

// 噪声事件。radius < 0 表示传遍全图。
struct NoiseEvent {
    Vec2i position;
    int radius = -1;

    bool reaches(Vec2i listener) const { return radius < 0 || manhattan(position, listener) <= radius; }
};

enum class GameStatus { Playing, Won, Lost };

} // namespace square_wave
