#include "game/World.h"

#include "common/Config.h"
#include "common/Grid.h"
#include "entity/Hunter.h"
#include "entity/Warden.h"

#include <algorithm>
#include <utility>

namespace square_wave {

namespace {

std::string modLabel(ItemKind kind) {
    switch (kind) {
    case ItemKind::Damage: return "STUN";
    case ItemKind::Pierce: return "PIERCE";
    case ItemKind::Silent: return "SILENT";
    }
    return "MOD";
}

template <typename T, typename Pred>
void eraseIf(std::vector<T>& v, Pred pred) {
    v.erase(std::remove_if(v.begin(), v.end(), pred), v.end());
}

void decay(std::vector<Marker>& markers) {
    for (Marker& m : markers) --m.turns;
    eraseIf(markers, [](const Marker& m) { return m.turns <= 0; });
}

void addMarker(std::vector<Marker>& markers, Vec2i p, int turns) {
    for (Marker& m : markers) {
        if (m.position == p) {
            m.turns = std::max(m.turns, turns);
            return;
        }
    }
    markers.push_back({p, turns});
}

} // namespace

World::World(Level level, unsigned seed)
    : level_(std::move(level)), player_(level_.layout().playerStart), random_(seed) {
    const LevelLayout& layout = level_.layout();
    fragments_ = layout.fragments;
    for (const ItemSpawn& item : layout.items) items_.push_back({item.position, item.kind});

    // 简单工厂：按关卡里的字符创建怪物。
    for (Vec2i p : layout.hunters) monsters_.push_back(std::make_unique<Hunter>(p));

    // 每个巡逻点分给离它最近的守卫，再按编号排序成巡逻路线。
    std::vector<std::vector<std::pair<int, Vec2i>>> routes(layout.wardens.size());
    for (const auto& point : layout.patrolPoints) {
        std::size_t best = 0;
        for (std::size_t i = 1; i < layout.wardens.size(); ++i)
            if (manhattan(layout.wardens[i], point.second) < manhattan(layout.wardens[best], point.second))
                best = i;
        if (!routes.empty()) routes[best].push_back(point);
    }
    for (std::size_t i = 0; i < layout.wardens.size(); ++i) {
        auto& route = routes[i];
        std::sort(route.begin(), route.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        std::vector<Vec2i> path;
        for (const auto& point : route) path.push_back(point.second);
        if (path.size() < 2) path.insert(path.begin(), layout.wardens[i]);
        monsters_.push_back(std::make_unique<Warden>(layout.wardens[i], std::move(path)));
    }
}

bool World::canSeePlayer(Vec2i origin, Direction facing, int range) const {
    if (origin == player_.position()) return true;
    Vec2i p = origin;
    for (int i = 0; i < range; ++i) {
        p += toVec(facing);
        if (level_.isWall(p)) return false;
        if (p == player_.position()) return true;
    }
    return false;
}

int World::randomInt(int lo, int hi) const {
    if (hi <= lo) return lo;
    std::uniform_int_distribution<int> dist(lo, hi);
    return dist(random_);
}

bool World::act(const Action& action) {
    events_ = TurnEvents{};
    if (status_ != GameStatus::Playing) return false;

    if (action.type == ActionType::ToggleMod) {
        if (player_.toggleArmed(action.slot)) {
            const auto& slot = player_.slots()[action.slot];
            events_.message = slot.mod->name() + (slot.armed ? " armed for next scan" : " disarmed");
        }
        return false; // 装备插件不消耗回合
    }
    if (action.type == ActionType::Move && !level_.contains(player_.position() + toVec(action.direction)))
        return false; // 无效输入不消耗回合

    // 1. 旧的闪光、回声衰减
    startTurn();
    // 2. 移墙回合先移墙，再执行玩家动作（扫描看到的是新地图）
    if (turns_.nextTurnShiftsWalls()) shiftWalls();

    // 3. 玩家行动
    const Vec2i before = player_.position();
    switch (action.type) {
    case ActionType::Move: doMove(action.direction); break;
    case ActionType::Scan: doScan(); break;
    case ActionType::Wait: break;
    case ActionType::ToggleMod: break;
    }

    // 4. 拾取；站上打开的出口立即胜利，怪物不再行动
    collectPickups();
    events_.turnPassed = true;
    if (exitOpen_ && level_.cellAt(player_.position()).tile == Tile::Exit) {
        status_ = GameStatus::Won;
        events_.message = "You escaped!";
        turns_.advance();
        return true;
    }

    // 5. 怪物行动、警报、碰撞
    updateMonsters(before);
    if (player_.isDead()) status_ = GameStatus::Lost;

    turns_.advance();
    return true;
}

void World::startTurn() {
    level_.decayFlashes();
    decay(echoes_);
    decay(glints_);
}

void World::shiftWalls() {
    std::vector<Vec2i> blocked = fragments_;
    for (const auto& m : monsters_) blocked.push_back(m->position());
    for (const auto& item : items_) blocked.push_back(item.position);
    for (const auto& point : level_.layout().patrolPoints) blocked.push_back(point.second);

    std::vector<Vec2i> targets = fragments_;
    for (Vec2i exit : level_.layout().exits) targets.push_back(exit);

    if (wallShifter_.shift(level_, player_.position(), blocked, targets, random_)) {
        level_.clearFlashes();
        events_.wallsShifted = true;
        events_.message = "The walls have shifted. Your map is out of date.";
    }
}

void World::doMove(Direction d) {
    const Vec2i target = player_.position() + toVec(d);
    if (level_.isWall(target)) {
        level_.illuminate(target, Config::flashTurns);
        events_.bumped = true;
        events_.message = "Bumped a wall. Nearby hunters heard it.";
        broadcastNoise({player_.position(), Config::collisionNoiseRadius});
        return;
    }
    player_.setPosition(target);
    if (level_.cellAt(target).tile == Tile::Exit) exitDiscovered_ = true;
}

void World::doScan() {
    PulseSpec pulse;
    pulse.origin = player_.position();
    player_.applyArmedMods(pulse); // 多态：每个已装备插件改写扫描参数
    lastScan_ = raycaster_.cast(level_, pulse);
    ++scans_;
    events_.scanned = true;

    for (Vec2i wall : lastScan_.illuminatedWalls) level_.illuminate(wall, Config::flashTurns);

    Grid<char> visited(level_.width(), level_.height(), 0);
    for (Vec2i p : lastScan_.visitedCells) visited[p] = 1;
    auto hit = [&](Vec2i p) { return level_.contains(p) && visited[p]; };

    for (const auto& m : monsters_) {
        if (!hit(m->position())) continue;
        addMarker(echoes_, m->position(), Config::echoTurns);
        if (pulse.stunTurns > 0) m->stun(pulse.stunTurns); // 每个怪物只结算一次
    }
    for (Vec2i f : fragments_)
        if (hit(f)) addMarker(glints_, f, Config::glintTurns);
    for (const auto& item : items_)
        if (hit(item.position)) addMarker(glints_, item.position, Config::glintTurns);
    for (Vec2i exit : level_.layout().exits) {
        if (hit(exit)) {
            addMarker(glints_, exit, Config::glintTurns);
            exitDiscovered_ = true;
        }
    }

    if (pulse.noisy) {
        broadcastNoise({player_.position(), -1});
    } else {
        events_.silentScan = true;
        events_.message = "Silent pulse. Nobody heard you.";
    }
}

void World::broadcastNoise(const NoiseEvent& noise) {
    for (const auto& m : monsters_) m->onNoise(noise);
}

void World::collectPickups() {
    const Vec2i p = player_.position();
    const auto fragmentHere = std::find(fragments_.begin(), fragments_.end(), p);
    if (fragmentHere != fragments_.end()) {
        fragments_.erase(fragmentHere);
        player_.addFragment();
        events_.pickedFragment = true;
        events_.message = "Fragment " + std::to_string(player_.fragments()) + "/" +
                          std::to_string(Config::requiredFragments) + " recovered.";
        if (player_.fragments() >= Config::requiredFragments && !exitOpen_) {
            exitOpen_ = true;
            exitDiscovered_ = true;
            events_.exitOpened = true;
            events_.message = "All fragments recovered. The exit is open!";
        }
    }

    for (auto it = items_.begin(); it != items_.end(); ++it) {
        if (it->position != p) continue;
        const ItemKind kind = it->kind;
        if (player_.addMod(makeMod(kind))) {
            items_.erase(it);
            events_.pickedItem = true;
            events_.message = "Picked up " + modLabel(kind) + " module. Press its number to arm it.";
        } else {
            events_.message = "Inventory full.";
        }
        break;
    }
}

void World::updateMonsters(Vec2i playerBefore) {
    std::vector<Vec2i> previous;
    previous.reserve(monsters_.size());
    bool alarm = false;
    for (auto& m : monsters_) {
        previous.push_back(m->position());
        m->update(*this); // 运行时多态：猎手追踪、守卫巡逻
        if (m->raisedAlarm()) alarm = true;
    }

    if (alarm) {
        broadcastNoise({player_.position(), -1});
        events_.alarm = true;
        events_.message = "A warden spotted you! Every hunter knows where you are.";
    }

    const Vec2i p = player_.position();
    bool hitThisTurn = false;
    for (std::size_t i = 0; i < monsters_.size(); ++i) {
        Entity& m = *monsters_[i];
        const bool sameCell = m.position() == p;
        const bool swapped = previous[i] == p && m.position() == playerBefore && playerBefore != p;
        if (!sameCell && !swapped) continue;
        if (!hitThisTurn) {
            player_.takeDamage(1); // 一回合最多扣 1 点
            hitThisTurn = true;
        }
        m.onCollideWithPlayer(farFloorCell(p));
    }
    if (hitThisTurn) {
        events_.damaged = true;
        events_.message = player_.isDead() ? "You were caught." : "You were caught! -1 HP";
    }
}

Vec2i World::farFloorCell(Vec2i awayFrom) {
    std::vector<Vec2i> candidates;
    Vec2i farthest = awayFrom;
    int bestDistance = -1;
    for (int y = 0; y < level_.height(); ++y) {
        for (int x = 0; x < level_.width(); ++x) {
            const Vec2i c{x, y};
            if (level_.cellAt(c).tile != Tile::Floor) continue;
            const int d = manhattan(c, awayFrom);
            if (d >= Config::knockbackMinDistance) candidates.push_back(c);
            if (d > bestDistance) {
                bestDistance = d;
                farthest = c;
            }
        }
    }
    if (candidates.empty()) return farthest;
    return candidates[static_cast<std::size_t>(randomInt(0, static_cast<int>(candidates.size()) - 1))];
}

} // namespace square_wave
