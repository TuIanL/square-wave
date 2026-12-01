#pragma once

#include "common/Config.h"

#include <optional>
#include <ostream>
#include <vector>

namespace square_wave {

struct Vec2i {
    int x = 0;
    int y = 0;

    constexpr Vec2i& operator+=(Vec2i other) {
        x += other.x;
        y += other.y;
        return *this;
    }
};

constexpr Vec2i operator+(Vec2i a, Vec2i b) { return a += b; }
constexpr Vec2i operator-(Vec2i a, Vec2i b) { return {a.x - b.x, a.y - b.y}; }
constexpr bool operator==(Vec2i a, Vec2i b) { return a.x == b.x && a.y == b.y; }
constexpr bool operator!=(Vec2i a, Vec2i b) { return !(a == b); }

inline std::ostream& operator<<(std::ostream& out, Vec2i position) {
    return out << '(' << position.x << ", " << position.y << ')';
}

enum class Direction { Up, Right, Down, Left };
enum class ActionType { Move, Scan, Wait };

struct Action {
    ActionType type = ActionType::Wait;
    Direction direction = Direction::Up;
};

enum class CellType { Floor, Wall, Exit };

struct Cell {
    CellType type = CellType::Floor;
    bool movable = false;
    int flash = 0;
};

struct PulseSpec {
    Vec2i origin;
    int radius = Config::pulseRadius;
    int pierceCount = 0;
    int stunTurns = 0;
    bool noisy = true;
};

struct ScanResult {
    std::vector<Vec2i> illuminatedWalls;
    std::vector<Vec2i> visitedCells;
};

struct NoiseEvent {
    Vec2i position;
    // 无半径限制时广播给所有怪物。
    std::optional<int> radius;
};

enum class GameStatus { Playing, Won, Lost };

}
