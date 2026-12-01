#pragma once

#include <cstdlib>
#include <ostream>

namespace square_wave {

// 二维整数坐标。运算符重载让地图坐标的加减和比较像内置类型一样自然。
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

inline std::ostream& operator<<(std::ostream& out, Vec2i p) {
    return out << '(' << p.x << ", " << p.y << ')';
}

inline int manhattan(Vec2i a, Vec2i b) { return std::abs(a.x - b.x) + std::abs(a.y - b.y); }

enum class Direction { Up, Right, Down, Left };

constexpr Vec2i toVec(Direction d) {
    switch (d) {
    case Direction::Up: return {0, -1};
    case Direction::Right: return {1, 0};
    case Direction::Down: return {0, 1};
    case Direction::Left: return {-1, 0};
    }
    return {0, 0};
}

// 取反方向。
constexpr Direction operator-(Direction d) {
    switch (d) {
    case Direction::Up: return Direction::Down;
    case Direction::Right: return Direction::Left;
    case Direction::Down: return Direction::Up;
    case Direction::Left: return Direction::Right;
    }
    return d;
}

inline constexpr Direction kAllDirections[] = {Direction::Up, Direction::Right, Direction::Down,
                                               Direction::Left};

// 由单步位移推出方向；不是单步位移时返回 fallback。
constexpr Direction directionOf(Vec2i step, Direction fallback) {
    if (step == Vec2i{0, -1}) return Direction::Up;
    if (step == Vec2i{1, 0}) return Direction::Right;
    if (step == Vec2i{0, 1}) return Direction::Down;
    if (step == Vec2i{-1, 0}) return Direction::Left;
    return fallback;
}

} // namespace square_wave
