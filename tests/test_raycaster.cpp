#include "TestFramework.h"
#include "TestHelpers.h"

#include "world/Raycaster.h"

#include <algorithm>

using namespace square_wave;

namespace {
bool has(const std::vector<Vec2i>& v, Vec2i p) { return std::find(v.begin(), v.end(), p) != v.end(); }
} // namespace

TEST_CASE("方形脉冲在边缘上有 8R 条射线") {
    for (int r = 1; r <= 7; ++r) CHECK(static_cast<int>(Raycaster::perimeterTargets({10, 10}, r).size()) == 8 * r);
    const auto line = Raycaster::line({0, 0}, {3, 0});
    CHECK(line.size() == 3);
    CHECK((line.back() == Vec2i{3, 0}));
}

TEST_CASE("射线在第一面墙处停止") {
    // 玩家右边 2 格有一面墙，墙后面的格子不会被看到
    const Level level = test::parseLevel(
        "###########\n"
        "#F.......F#\n"
        "#.........#\n"
        "#...P.#...#\n"
        "#.........#\n"
        "#F.......D#\n"
        "###########\n");
    PulseSpec pulse;
    pulse.origin = {4, 3};
    pulse.radius = 5;
    const ScanResult r = Raycaster{}.cast(level, pulse);
    CHECK(has(r.illuminatedWalls, {6, 3}));
    CHECK(!has(r.visitedCells, {7, 3})); // 被墙挡住
    CHECK(has(r.visitedCells, {5, 3}));
    CHECK(!has(r.visitedCells, {4, 3})); // 不含起点

    // 去重
    auto walls = r.illuminatedWalls;
    std::sort(walls.begin(), walls.end(), [](Vec2i a, Vec2i b) { return a.y != b.y ? a.y < b.y : a.x < b.x; });
    CHECK(std::adjacent_find(walls.begin(), walls.end()) == walls.end());
}

TEST_CASE("穿透插件允许射线穿过一面墙") {
    const Level level = test::parseLevel(
        "###########\n"
        "#F.......F#\n"
        "#...P.#...#\n"
        "#F.......D#\n"
        "###########\n");
    PulseSpec pulse;
    pulse.origin = {4, 2};
    pulse.radius = 5;
    pulse.pierceCount = 1;
    const ScanResult r = Raycaster{}.cast(level, pulse);
    CHECK(has(r.illuminatedWalls, {6, 2}));
    CHECK(has(r.visitedCells, {7, 2})); // 穿过墙看到后面
    CHECK(has(r.visitedCells, {9, 2}));  // 一直看到半径边缘
}

TEST_CASE("射线不能挤过对角缝隙") {
    // 玩家被困在角落：右边和下边都是墙，斜下方的空地看不到
    const Level level = test::parseLevel(
        "#######\n"
        "#P#..F#\n"
        "##....#\n"
        "#F...D#\n"
        "#....F#\n"
        "#######\n");
    PulseSpec pulse;
    pulse.origin = {1, 1};
    pulse.radius = 4;
    const ScanResult r = Raycaster{}.cast(level, pulse);
    CHECK(r.visitedCells.empty());
    CHECK(has(r.illuminatedWalls, {2, 1}));
    CHECK(has(r.illuminatedWalls, {1, 2}));
}
