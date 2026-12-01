#include "TestFramework.h"
#include "TestHelpers.h"

#include "common/Config.h"
#include "common/Grid.h"
#include "world/WallShifter.h"

#include <sstream>

using namespace square_wave;

TEST_CASE("Vec2i operators and Grid access") {
    Vec2i a{2, 3};
    a += Vec2i{1, -1};
    CHECK((a == Vec2i{3, 2}));
    CHECK((a - Vec2i{1, 1} == Vec2i{2, 1}));
    CHECK((a != Vec2i{0, 0}));
    CHECK(manhattan({0, 0}, {3, -4}) == 7);
    CHECK((-Direction::Left == Direction::Right));
    std::ostringstream out;
    out << Vec2i{4, 5};
    CHECK(out.str() == "(4, 5)");

    Grid<int> g(4, 3, 7);
    g(1, 2) = 9;
    CHECK((g[Vec2i{1, 2}] == 9));
    CHECK(g(0, 0) == 7);
    CHECK(g.contains({3, 2}));
    CHECK(!g.contains({4, 0}));
    CHECK(!g.contains({0, -1}));
}

TEST_CASE("all shipped levels load and every goal is reachable") {
    for (const char* name : {"levels/level1.txt", "levels/level2.txt", "levels/level3.txt"}) {
        const Level level = LevelLoader{}.load(test::assetPath(name));
        const LevelLayout& layout = level.layout();
        CHECK(level.width() == Config::mapWidth);
        CHECK(level.height() == Config::mapHeight);
        CHECK(static_cast<int>(layout.fragments.size()) == Config::requiredFragments);
        CHECK(!layout.exits.empty());
        std::vector<Vec2i> goals = layout.fragments;
        goals.insert(goals.end(), layout.exits.begin(), layout.exits.end());
        for (const auto& item : layout.items) goals.push_back(item.position);
        for (Vec2i h : layout.hunters) goals.push_back(h);
        for (Vec2i w : layout.wardens) goals.push_back(w);
        CHECK(WallShifter::allReachable(level, layout.playerStart, goals));
    }
}

TEST_CASE("loader parses symbols") {
    const Level level = test::parseLevel(
        "; Tiny\n"
        "#######\n"
        "#P=F.d#\n"
        "#F.W12#\n"
        "#F.D.s#\n"
        "#######\n");
    const LevelLayout& layout = level.layout();
    CHECK(layout.name == "Tiny");
    CHECK((layout.playerStart == Vec2i{1, 1}));
    CHECK(level.isWall({2, 1}));
    CHECK(level.cellAt({2, 1}).movable);
    CHECK(!level.cellAt({0, 0}).movable);
    CHECK(level.cellAt({3, 3}).tile == Tile::Exit);
    CHECK(!level.isWall({3, 3}));
    CHECK(layout.wardens.size() == 1);
    CHECK(layout.patrolPoints.size() == 2);
    CHECK(layout.items.size() == 2);
    CHECK(level.isWall({-1, 0})); // 界外当作墙
}

TEST_CASE("loader rejects invalid levels") {
    LevelLoader loader;
    CHECK_THROWS(loader.parse(""));
    CHECK_THROWS(loader.parse("#####\n#PFF#\n#F.D#\n#####\n#")); // 行长不一致
    CHECK_THROWS(loader.parse("#####\n#.FF#\n#F.D#\n#####\n"));  // 没有 P
    CHECK_THROWS(loader.parse("######\n#PFFF#\n#F..D#\n######\n")); // 4 个碎片
    CHECK_THROWS(loader.parse("#####\n#PFF#\n#FxD#\n#####\n"));  // 未知字符
    CHECK_THROWS(loader.parse("#####\n.PFF#\n#F.D#\n#####\n"));  // 外圈不是墙
    CHECK_THROWS(loader.parse("#####\n#PFF#\n#F..#\n#####\n"));  // 没有出口
    CHECK_THROWS(loader.parse("######\n#PFFW#\n#F.D.#\n######\n")); // 守卫没有巡逻点
    CHECK_THROWS(loader.load("does/not/exist.txt"));
}
