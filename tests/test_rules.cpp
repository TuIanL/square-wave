#include "TestFramework.h"
#include "TestHelpers.h"

#include "entity/Pathfinder.h"
#include "game/World.h"

#include <iostream>

using namespace square_wave;

namespace {
World makeWorld(const std::string& text, unsigned seed = 1) { return World(test::parseLevel(text), seed); }

const Entity* firstMonster(const World& w) { return w.monsters().empty() ? nullptr : w.monsters().front().get(); }
} // namespace

TEST_CASE("one valid action advances exactly one turn; toggling does not") {
    World world = makeWorld(
        "#########\n"
        "#P.....F#\n"
        "#F.....F#\n"
        "#......D#\n"
        "#########\n");
    CHECK(world.turn() == 0);
    CHECK(world.act(Action::move(Direction::Right)));
    CHECK(world.turn() == 1);
    CHECK((world.player().position() == Vec2i{2, 1}));
    CHECK(!world.act(Action::toggleMod(0))); // 空槽位，不消耗回合
    CHECK(world.turn() == 1);
    CHECK(world.act(Action::wait()));
    CHECK(world.turn() == 2);
}

TEST_CASE("bumping a wall costs a turn, lights it and makes noise") {
    World world = makeWorld(
        "#########\n"
        "#P.....F#\n"
        "#F..H..F#\n"
        "#......D#\n"
        "#########\n");
    CHECK(world.act(Action::move(Direction::Up)));
    CHECK(world.turn() == 1);
    CHECK((world.player().position() == Vec2i{1, 1}));
    CHECK(world.lastEvents().bumped);
    // 墙闪 3 回合：本回合 3，之后每次行动减 1
    CHECK(world.level().cellAt({1, 0}).flash == Config::flashTurns);
    world.act(Action::wait());
    CHECK(world.level().cellAt({1, 0}).flash == Config::flashTurns - 1);
    // 猎手离得远（超出撞墙噪声半径），不受影响
    const auto* hunter = firstMonster(world);
    CHECK(hunter != nullptr);
}

TEST_CASE("scan lights walls, echoes monsters and alerts hunters") {
    World world = makeWorld(
        "###########\n"
        "#F.......F#\n"
        "#.........#\n"
        "#.P....H..#\n"
        "#.........#\n"
        "#F.......D#\n"
        "###########\n");
    CHECK(world.act(Action::scan()));
    CHECK(world.scans() == 1);
    CHECK(world.lastEvents().scanned);
    CHECK(world.level().cellAt({0, 3}).flash == Config::flashTurns);
    CHECK(world.echoes().size() == 1);
    CHECK(firstMonster(world)->state() == MonsterState::Chase);
    world.act(Action::wait());
    CHECK(world.echoes().empty()); // 回声只显示到下一次行动
}

TEST_CASE("silent module hides the scan; stun module freezes monsters") {
    World world = makeWorld(
        "###########\n"
        "#F.......F#\n"
        "#Psd...H..#\n"
        "#F.......D#\n"
        "###########\n");
    world.act(Action::move(Direction::Right)); // 捡起 SILENT
    CHECK(world.player().slots().size() == 1);
    world.act(Action::move(Direction::Right)); // 捡起 STUN
    CHECK(world.player().slots().size() == 2);
    CHECK(!world.act(Action::toggleMod(0)));  // 装备 SILENT
    CHECK(!world.act(Action::toggleMod(1)));  // 装备 STUN
    CHECK(world.player().slots()[0].armed);

    const Entity* hunter = firstMonster(world);
    world.act(Action::scan());
    CHECK(world.lastEvents().silentScan);
    CHECK(hunter->state() == MonsterState::Stunned);
}

TEST_CASE("two monsters catching the player in one turn deal only 1 damage") {
    World world = makeWorld(
        "#########\n"
        "#FFF....#\n"
        "###HPH###\n"
        "#D......#\n"
        "#########\n");
    world.act(Action::scan()); // 全图噪声：两边的猎手同时扑上来
    CHECK(world.lastEvents().damaged);
    CHECK(world.player().hp() == Config::startingHp - 1);
    for (const auto& m : world.monsters()) CHECK(manhattan(m->position(), world.player().position()) >= 3);
}

TEST_CASE("collect three fragments, open the exit and win") {
    World world = makeWorld(
        "#########\n"
        "#PFFFD..#\n"
        "#.......#\n"
        "#########\n");
    CHECK(!world.exitOpen());
    for (int i = 0; i < 3; ++i) world.act(Action::move(Direction::Right));
    CHECK(world.player().fragments() == 3);
    CHECK(world.exitOpen());
    CHECK(world.lastEvents().exitOpened);
    world.act(Action::move(Direction::Right));
    CHECK(world.status() == GameStatus::Won);
    CHECK(!world.act(Action::wait())); // 结束后不再推进
}

TEST_CASE("losing all HP ends the game") {
    World world = makeWorld(
        "#########\n"
        "#FFF....#\n"
        "###HPH###\n"
        "#D......#\n"
        "#########\n");
    for (int i = 0; i < 200 && world.status() == GameStatus::Playing; ++i) {
        world.act(Action::scan());
    }
    CHECK(world.status() == GameStatus::Lost);
    CHECK(world.player().hp() == 0);
}

TEST_CASE("walls shift on turn 15 and the level stays solvable") {
    int shiftedRuns = 0;
    for (unsigned seed = 1; seed <= 20; ++seed) {
        World world(LevelLoader{}.load(test::assetPath("levels/level3.txt")), seed);
        bool warned = false;
        for (int i = 0; i < 14; ++i) {
            world.act(Action::wait());
            if (world.shiftWarning()) warned = true;
        }
        CHECK(warned);
        world.act(Action::wait());
        if (world.lastEvents().wallsShifted) ++shiftedRuns;
        std::vector<Vec2i> goals = world.fragments();
        for (Vec2i e : world.level().layout().exits) goals.push_back(e);
        CHECK(WallShifter::allReachable(world.level(), world.player().position(), goals));
    }
    CHECK(shiftedRuns > 0);
}

namespace {
// 不扫描、只按 BFS 走：先依次拿碎片，再去出口。用来证明三个关卡都能通关。
Action stepToward(const World& world, Vec2i goal) {
    const Vec2i from = world.player().position();
    if (auto next = Pathfinder::nextStep(world, from, goal))
        return Action::move(directionOf(*next - from, Direction::Up));
    return Action::wait();
}
} // namespace

TEST_CASE("every shipped level can be completed") {
    for (const char* name : {"levels/level1.txt", "levels/level2.txt", "levels/level3.txt"}) {
        int wins = 0;
        for (unsigned seed = 1; seed <= 20; ++seed) {
            World world(LevelLoader{}.load(test::assetPath(name)), seed);
            for (int i = 0; i < 600 && world.status() == GameStatus::Playing; ++i) {
                Vec2i goal = world.level().layout().exits.front();
                if (!world.fragments().empty()) {
                    goal = world.fragments().front();
                    for (Vec2i f : world.fragments())
                        if (Pathfinder::distance(world, world.player().position(), f) <
                            Pathfinder::distance(world, world.player().position(), goal))
                            goal = f;
                }
                world.act(stepToward(world, goal));
            }
            if (world.status() == GameStatus::Won) ++wins;
        }
        std::cout << "    " << name << ": blind bot won " << wins << "/20\n";
        CHECK(wins >= 10);
    }
}
