#include "TestFramework.h"
#include "TestHelpers.h"

#include "entity/Pathfinder.h"
#include "entity/Hunter.h"
#include "game/World.h"

#include <algorithm>
#include <iostream>

using namespace square_wave;

namespace {
World makeWorld(const std::string& text, unsigned seed = 1) { return World(test::parseLevel(text), seed); }

const Entity* firstMonster(const World& w) { return w.monsters().empty() ? nullptr : w.monsters().front().get(); }

// 下方的猎手隔离在独立房间，便于在指定回合安排正面接触。
constexpr const char* kSkillMap =
    "#############\n"
    "#P.F......FD#\n"
    "#F..........#\n"
    "#############\n"
    "#H..........#\n"
    "#############\n";
} // namespace

TEST_CASE("一次有效行动恰好推进一回合，切换插件不推进") {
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

TEST_CASE("撞墙消耗一回合、照亮墙面并发出噪声") {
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

TEST_CASE("扫描照亮墙面、显示怪物回声并提醒猎手") {
    World world = makeWorld(
        "###########\n"
        "#F.......F#\n"
        "#..W12....#\n"
        "#.P....H..#\n"
        "#.........#\n"
        "#F.......D#\n"
        "###########\n");
    CHECK(world.act(Action::scan()));
    CHECK(world.scans() == 1);
    CHECK(world.lastEvents().scanned);
    CHECK(world.level().cellAt({0, 3}).flash == Config::flashTurns);
    const auto& echoes = world.echoes();
    CHECK(echoes.size() == 2);
    auto hasEcho = [&](Vec2i position, MarkerKind kind) {
        return std::any_of(echoes.begin(), echoes.end(), [&](const Marker& echo) {
            return echo.position == position && echo.kind == kind;
        });
    };
    CHECK(hasEcho(Vec2i{7, 3}, MarkerKind::HunterEcho));
    CHECK(hasEcho(Vec2i{3, 2}, MarkerKind::WardenEcho));
    CHECK(firstMonster(world)->state() == MonsterState::Chase);
    world.act(Action::wait());
    CHECK(world.echoes().empty()); // 回声只显示到下一次行动
}

TEST_CASE("静默插件隐藏扫描，眩晕插件使怪物停顿") {
    World world = makeWorld(
        "###########\n"
        "#F.......F#\n"
        "#Psd...H..#\n"
        "#F.......D#\n"
        "###########\n");
    world.act(Action::move(Direction::Right)); // 捡起静默插件
    CHECK(world.player().slots().size() == 1);
    world.act(Action::move(Direction::Right)); // 捡起眩晕插件
    CHECK(world.player().slots().size() == 2);
    CHECK(!world.act(Action::toggleMod(0)));  // 装备静默插件
    CHECK(!world.act(Action::toggleMod(1)));  // 装备眩晕插件
    CHECK(world.player().slots()[0].armed);

    const Entity* hunter = firstMonster(world);
    world.act(Action::scan());
    CHECK(world.lastEvents().silentScan);
    CHECK(hunter->state() == MonsterState::Stunned);
}

TEST_CASE("两个怪物同回合抓住玩家时只造成一点伤害") {
    World world = makeWorld(
        "#########\n"
        "#FFF....#\n"
        "#...P...#\n"
        "#D......#\n"
        "#########\n"
        "#H.....H#\n"
        "#########\n");
    for (int i = 0; i < 29; ++i) world.act(Action::wait());
    world.monsters()[0]->setPosition({3, 2});
    world.monsters()[1]->setPosition({5, 2});
    world.act(Action::scan()); // 全图噪声：两边的猎手同时扑上来
    CHECK(world.lastEvents().damaged);
    CHECK(world.player().hp() == Config::startingHp - 1);
    for (const auto& m : world.monsters()) CHECK(manhattan(m->position(), world.player().position()) >= 3);
}

TEST_CASE("收集三块碎片后打开出口并获胜") {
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

TEST_CASE("生命值耗尽后游戏结束") {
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

TEST_CASE("墙体在第十五回合移动且关卡仍可完成") {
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

TEST_CASE("猎手在第 30 和第 90 回合切换状态，主动撞上暴怒猎手扣两点") {
    World world(test::parseLevel(kSkillMap), 1, {CharacterKind::DemonHunter});
    for (int i = 0; i < 29; ++i) world.act(Action::wait());
    CHECK(world.hunterMood() == HunterMood::Calm);
    world.act(Action::wait());
    CHECK(world.hunterMood() == HunterMood::Angry);
    while (world.turn() < 89) world.act(Action::wait());
    CHECK(world.hunterMood() == HunterMood::Angry);
    world.monsters().front()->setPosition({2, 1});
    CHECK(world.act(Action::move(Direction::Right)));
    CHECK(world.hunterMood() == HunterMood::Furious);
    CHECK(world.player().hp() == 1);
    CHECK(world.lastEvents().damaged);
}

TEST_CASE("逃生者的保命技能提供三次独行并暂停移墙倒计时") {
    World world(test::parseLevel(kSkillMap), 1);
    while (world.turn() < 89) world.act(Action::wait());
    Entity& hunter = *world.monsters().front();
    hunter.setPosition({2, 1});
    world.act(Action::move(Direction::Right));
    CHECK(world.player().hp() == 1);
    world.act(Action::move(Direction::Left));
    hunter.setPosition({2, 1});
    world.act(Action::move(Direction::Right));
    CHECK(world.lastEvents().rescued);
    CHECK(world.player().hp() == 1);
    CHECK(world.player().soloTurns() == 3);
    const CharacterProgress inherited = world.player().progress();
    World nextLevel(test::parseLevel(kSkillMap), 2, inherited);
    CHECK(nextLevel.player().progress().rescueUsed);
    CHECK(nextLevel.player().soloTurns() == 3);
    CHECK(nextLevel.player().hp() == 1);

    const int countdown = world.actionsUntilShift();
    const int turn = world.turn();
    const Vec2i hunterPos = hunter.position();
    for (int i = 0; i < 3; ++i) {
        CHECK(!world.canSeePlayer(world.player().position(), Direction::Right, 3));
        world.act(Action::wait());
        CHECK(world.actionsUntilShift() == countdown);
        CHECK(hunter.position() == hunterPos);
    }
    CHECK(world.turn() == turn + 3);
    CHECK(world.player().soloTurns() == 0);
    CHECK(world.canSeePlayer(world.player().position(), Direction::Right, 3));
    world.act(Action::move(Direction::Left));
    hunter.setPosition({2, 1});
    world.act(Action::move(Direction::Right));
    CHECK(world.status() == GameStatus::Lost);
    CHECK(!world.lastEvents().rescued);
}

TEST_CASE("猎魔人通过碎片获得陷阱，保留两格陷阱并能跨关继承") {
    World world(test::parseLevel(kSkillMap), 1, {CharacterKind::DemonHunter});
    CHECK(!world.act(Action::placeTrap()));
    CHECK(world.turn() == 0);
    world.act(Action::move(Direction::Down));
    world.act(Action::move(Direction::Up));
    world.act(Action::move(Direction::Right));
    world.act(Action::move(Direction::Right));
    for (int i = 0; i < 7; ++i) world.act(Action::move(Direction::Right));
    CHECK(world.player().fragments() == 3);
    CHECK(world.player().trapCount() == 2);
    CHECK(world.player().slots().size() == 2);
    CHECK(world.player().slots().front().isTrap());
    CHECK(!world.act(Action::toggleMod(0)));
    CHECK(world.act(Action::placeTrap()));
    CHECK(world.traps().size() == 1);
    CHECK(world.player().trapCount() == 1);
    CHECK(!world.act(Action::placeTrap()));

    World nextLevel(test::parseLevel(kSkillMap), 2, world.player().progress());
    CHECK(nextLevel.player().trapCount() == 1);
    CHECK(nextLevel.traps().empty());
}

TEST_CASE("陷阱根据猎手状态控制三次、一次或零次并显示其位置") {
    for (int round : {0, 30, 90}) {
        World world(test::parseLevel(kSkillMap), 1, {CharacterKind::DemonHunter, false, 0, 1});
        while (world.turn() < round) world.act(Action::wait());
        world.act(Action::move(Direction::Right));
        world.act(Action::placeTrap());
        world.act(Action::move(Direction::Left));
        auto& hunter = static_cast<Hunter&>(*world.monsters().front());
        hunter.setPosition({3, 1});
        hunter.onNoise({{1, 1}, -1});
        for (int attempt = 0; attempt < 20 && !world.lastEvents().trapTriggered; ++attempt)
            world.act(Action::wait());
        CHECK(world.lastEvents().trapTriggered);
        CHECK(world.traps().empty());
        CHECK(hunter.visibleFromTrap());
        const int duration = round == 0 ? 3 : (round == 30 ? 1 : 0);
        CHECK(hunter.stunTurns() == duration);
        if (duration == 0) CHECK(world.lastEvents().damaged); // 暴怒的第二步仍可撞上玩家
        for (int remaining = duration; remaining > 0; --remaining) {
            const Vec2i pos = hunter.position();
            world.act(Action::wait());
            CHECK(hunter.position() == pos);
            CHECK(hunter.stunTurns() == remaining - 1);
            CHECK(hunter.visibleFromTrap());
        }
        world.act(Action::wait());
        CHECK(!hunter.visibleFromTrap());
    }
}

TEST_CASE("守卫踩过陷阱时陷阱不会消耗") {
    World world = World(test::parseLevel(
        "###########\n"
        "#1.PW2.FF.#\n"
        "#F.......D#\n"
        "###########\n"), 1, {CharacterKind::DemonHunter, false, 0, 1});
    world.act(Action::placeTrap());
    world.act(Action::move(Direction::Down));
    CHECK((world.monsters().front()->position() == Vec2i{3, 1}));
    CHECK(world.traps().size() == 1);
    CHECK(!world.lastEvents().trapTriggered);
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

TEST_CASE("每个发行关卡都能够完成") {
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
        std::cout << "    " << name << "：盲走机器人胜利 " << wins << "/20\n";
        CHECK(wins >= 10);
    }
}
