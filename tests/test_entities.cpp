#include "TestFramework.h"
#include "TestHelpers.h"

#include "entity/Entity.h"
#include "entity/Hunter.h"
#include "entity/Pathfinder.h"
#include "entity/TurnManager.h"
#include "entity/Warden.h"

#include <memory>
#include <vector>

using namespace square_wave;

namespace {
const char* kOpenMap =
    "###########\n"
    "#F.......F#\n"
    "#.........#\n"
    "#....P....#\n"
    "#.........#\n"
    "#F.......D#\n"
    "###########\n";
} // namespace

TEST_CASE("derived destructors run through base pointers") {
    const int before = Hunter::liveCount();
    {
        std::vector<std::unique_ptr<Entity>> monsters;
        monsters.push_back(std::make_unique<Hunter>(Vec2i{1, 1}));
        monsters.push_back(std::make_unique<Hunter>(Vec2i{2, 1}));
        CHECK(Hunter::liveCount() == before + 2);
    }
    CHECK(Hunter::liveCount() == before); // 虚析构保证 ~Hunter() 被调用
}

TEST_CASE("hunter chases noise, searches, then goes idle") {
    const Level level = test::parseLevel(kOpenMap);
    test::FakeView view(level, {5, 3});
    Hunter hunter({1, 2});
    hunter.onNoise({{8, 4}, -1});
    CHECK(hunter.state() == MonsterState::Chase);
    for (int i = 0; i < 20 && hunter.position() != Vec2i{8, 4}; ++i) hunter.update(view);
    CHECK((hunter.position() == Vec2i{8, 4}));
    CHECK(hunter.state() == MonsterState::Search);
    for (int i = 0; i < Config::hunterSearchTurns; ++i) hunter.update(view);
    CHECK(hunter.state() == MonsterState::Idle);
}

TEST_CASE("hunter ignores noise outside its radius") {
    Hunter hunter({1, 1});
    hunter.onNoise({{9, 5}, Config::collisionNoiseRadius});
    CHECK(hunter.state() == MonsterState::Idle);
    hunter.onNoise({{2, 2}, Config::collisionNoiseRadius});
    CHECK(hunter.state() == MonsterState::Chase);
}

TEST_CASE("stun skips the next N actions") {
    const Level level = test::parseLevel(kOpenMap);
    test::FakeView view(level, {5, 3});
    Hunter hunter({1, 2});
    hunter.onNoise({{8, 2}, -1});
    hunter.stun(2);
    CHECK(hunter.state() == MonsterState::Stunned);
    hunter.update(view);
    hunter.update(view);
    CHECK((hunter.position() == Vec2i{1, 2}));
    hunter.update(view);
    CHECK((hunter.position() == Vec2i{2, 2}));
}

TEST_CASE("warden patrols every other turn and raises the alarm on sight") {
    const Level level = test::parseLevel(kOpenMap);
    test::FakeView view(level, {9, 4}); // 玩家不在视线里
    Warden warden({2, 2}, {{2, 2}, {6, 2}});
    warden.update(view);
    CHECK((warden.position() == Vec2i{2, 2})); // 第 1 回合不动
    warden.update(view);
    CHECK((warden.position() == Vec2i{3, 2})); // 第 2 回合走一格，面朝右
    CHECK(warden.facing() == Direction::Right);
    CHECK(!warden.raisedAlarm());

    view.setPlayer({5, 2}); // 正前方 2 格
    warden.update(view);
    CHECK(warden.raisedAlarm());
    CHECK(warden.state() == MonsterState::Alert);
}

TEST_CASE("warden sight is blocked by walls") {
    const Level level = test::parseLevel(
        "###########\n"
        "#F.......F#\n"
        "#...#P....#\n"
        "#F.......D#\n"
        "###########\n");
    test::FakeView view(level, {5, 2});
    CHECK(!view.canSeePlayer({2, 2}, Direction::Right, 3));
    CHECK(view.canSeePlayer({7, 2}, Direction::Left, 3));
}

TEST_CASE("pathfinder handles unreachable targets") {
    const Level level = test::parseLevel(
        "#########\n"
        "#P..#..F#\n"
        "#F..#.D.#\n"
        "#F..#...#\n"
        "#########\n");
    test::FakeView view(level, {1, 1});
    CHECK(!Pathfinder::nextStep(view, {1, 1}, {6, 2}).has_value());
    CHECK(Pathfinder::distance(view, {1, 1}, {6, 2}) == -1);
    CHECK(Pathfinder::distance(view, {1, 1}, {3, 3}) == 4);
}

TEST_CASE("turn manager warns before shifting walls") {
    TurnManager turns;
    for (int i = 0; i < 12; ++i) turns.advance();
    CHECK(!turns.shouldWarn());
    turns.advance(); // 13 回合已完成
    CHECK(turns.shouldWarn());
    CHECK(!turns.nextTurnShiftsWalls());
    turns.advance(); // 14
    CHECK(turns.nextTurnShiftsWalls());
    turns.advance(); // 15
    CHECK(!turns.shouldWarn());
}
