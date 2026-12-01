#include "TestFramework.h"
#include "TestHelpers.h"

#include "entity/Player.h"
#include "world/PulseMod.h"
#include "world/WallShifter.h"

#include <memory>
#include <random>
#include <vector>

using namespace square_wave;

TEST_CASE("pulse mods rewrite the pulse polymorphically") {
    std::vector<std::unique_ptr<PulseMod>> mods;
    mods.push_back(makeMod(ItemKind::Damage));
    mods.push_back(makeMod(ItemKind::Pierce));
    mods.push_back(makeMod(ItemKind::Silent));
    PulseSpec pulse;
    for (const auto& mod : mods) mod->onCast(pulse); // 不判断具体类型
    CHECK(pulse.stunTurns == Config::stunTurns);
    CHECK(pulse.pierceCount == 1);
    CHECK(!pulse.noisy);
    CHECK(mods[0]->name() == "STUN");
    CHECK(mods[2]->kind() == ItemKind::Silent);
}

TEST_CASE("player inventory: capacity, arming and charges") {
    Player player({1, 1});
    CHECK(player.addMod(makeMod(ItemKind::Damage)));
    CHECK(player.addMod(makeMod(ItemKind::Pierce)));
    CHECK(player.addMod(makeMod(ItemKind::Silent)));
    CHECK(!player.addMod(makeMod(ItemKind::Silent))); // 满了
    CHECK(player.slots().size() == 3);

    CHECK(player.toggleArmed(0));
    CHECK(!player.toggleArmed(5));
    for (int i = 0; i < Config::damageModCharges; ++i) {
        PulseSpec pulse;
        player.applyArmedMods(pulse);
        CHECK(pulse.stunTurns == Config::stunTurns);
    }
    CHECK(player.slots().size() == 2); // 次数用完自动移除
    PulseSpec plain;
    player.applyArmedMods(plain); // 没有装备的插件不生效
    CHECK(plain.stunTurns == 0 && plain.noisy && plain.pierceCount == 0);

    player.takeDamage(1);
    CHECK(player.hp() == Config::startingHp - 1);
    player.takeDamage(99);
    CHECK(player.isDead());
}

TEST_CASE("wall shift keeps every goal reachable") {
    for (const char* name : {"levels/level1.txt", "levels/level2.txt", "levels/level3.txt"}) {
        Level level = LevelLoader{}.load(test::assetPath(name));
        const LevelLayout layout = level.layout();
        std::vector<Vec2i> targets = layout.fragments;
        targets.insert(targets.end(), layout.exits.begin(), layout.exits.end());
        std::vector<Vec2i> blocked = layout.fragments;
        for (const auto& item : layout.items) blocked.push_back(item.position);
        std::mt19937 random(12345);
        int shifted = 0;
        for (int i = 0; i < 300; ++i) {
            if (WallShifter{}.shift(level, layout.playerStart, blocked, targets, random)) ++shifted;
            CHECK(WallShifter::allReachable(level, layout.playerStart, targets));
            for (Vec2i b : blocked) CHECK(!level.isWall(b));
        }
        CHECK(shifted > 0);
    }
}

TEST_CASE("wall shift that would cut the map is rolled back completely") {
    // 唯一能移动的方向是往上，那样会堵死走廊，所以每次都必须撤销
    const std::string text =
        "#########\n"
        "#P......#\n"
        "#####=#.#\n"
        "#F.F.F.D#\n"
        "#########\n";
    Level level = test::parseLevel(text);
    const LevelLayout layout = level.layout();
    std::vector<Vec2i> targets = layout.fragments;
    targets.push_back(layout.exits.front());
    for (unsigned seed = 0; seed < 50; ++seed) {
        std::mt19937 random(seed);
        CHECK(!WallShifter{}.shift(level, layout.playerStart, layout.fragments, targets, random));
        CHECK(level.isWall({5, 2}));
        CHECK(!level.isWall({5, 1}));
    }
}
