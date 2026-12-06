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

TEST_CASE("通过基类指针能够调用派生类析构函数") {
    const int before = Hunter::liveCount();
    {
        std::vector<std::unique_ptr<Entity>> monsters;
        monsters.push_back(std::make_unique<Hunter>(Vec2i{1, 1}));
        monsters.push_back(std::make_unique<Hunter>(Vec2i{2, 1}));
        CHECK(Hunter::liveCount() == before + 2);
    }
    CHECK(Hunter::liveCount() == before); // 虚析构保证 ~Hunter() 被调用
}

TEST_CASE("猎手追逐噪声并搜索，随后恢复闲置") {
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

TEST_CASE("猎手忽略范围外的噪声") {
    Hunter hunter({1, 1});
    hunter.onNoise({{9, 5}, Config::collisionNoiseRadius});
    CHECK(hunter.state() == MonsterState::Idle);
    hunter.onNoise({{2, 2}, Config::collisionNoiseRadius});
    CHECK(hunter.state() == MonsterState::Chase);
}

TEST_CASE("猎手在平静时按概率移动，生气和暴怒时获得固定步数") {
    class HighRollView : public test::FakeView {
    public:
        using FakeView::FakeView;
        int randomInt(int, int hi) const override { return hi; }
    };
    const Level level = test::parseLevel(kOpenMap);
    test::FakeView lowRoll(level, {5, 3});
    HighRollView highRoll(level, {5, 3});
    Hunter hunter({1, 2});
    CHECK(hunter.startTurn(lowRoll, HunterMood::Calm) == 1);
    CHECK(hunter.startTurn(highRoll, HunterMood::Calm) == 0);
    CHECK(hunter.startTurn(highRoll, HunterMood::Angry) == 1);
    CHECK(hunter.startTurn(highRoll, HunterMood::Furious) == 2);
    hunter.stun(1);
    CHECK(hunter.startTurn(highRoll, HunterMood::Furious) == 0);
    CHECK(hunter.startTurn(highRoll, HunterMood::Furious) == 2);
}

TEST_CASE("眩晕会跳过接下来的若干次行动") {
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

TEST_CASE("守卫每隔一回合巡逻并在看见玩家时报警") {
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

TEST_CASE("守卫的视线会被墙阻挡") {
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

TEST_CASE("寻路器能够处理不可到达的目标") {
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

TEST_CASE("回合管理器会在墙体移动前预警") {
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
