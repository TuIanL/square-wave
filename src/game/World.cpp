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
    case ItemKind::Damage: return "眩晕";
    case ItemKind::Pierce: return "穿透";
    case ItemKind::Silent: return "静默";
    }
    return "插件";
}

template <typename T, typename Pred>
void eraseIf(std::vector<T>& v, Pred pred) {
    v.erase(std::remove_if(v.begin(), v.end(), pred), v.end());
}

void decay(std::vector<Marker>& markers) {
    for (Marker& m : markers) --m.turns;
    eraseIf(markers, [](const Marker& m) { return m.turns <= 0; });
}

void addMarker(std::vector<Marker>& markers, Vec2i p, int turns, MarkerKind kind = MarkerKind::Glint) {
    for (Marker& m : markers) {
        if (m.position == p && m.kind == kind) {
            m.turns = std::max(m.turns, turns);
            return;
        }
    }
    markers.push_back({p, turns, kind});
}

} // namespace

World::World(Level level, unsigned seed, CharacterProgress progress)
    : level_(std::move(level)), player_(makeCharacter(level_.layout().playerStart, progress)), random_(seed) {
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
    if (player_->soloTurns() > 0) return false;
    if (origin == player_->position()) return true;
    Vec2i p = origin;
    for (int i = 0; i < range; ++i) {
        p += toVec(facing);
        if (level_.isWall(p)) return false;
        if (p == player_->position()) return true;
    }
    return false;
}

HunterMood World::hunterMood() const { return hunterMoodAtTurn(turn()); }

int World::randomInt(int lo, int hi) const {
    if (hi <= lo) return lo;
    std::uniform_int_distribution<int> dist(lo, hi);
    return dist(random_);
}

bool World::act(const Action& action) {
    events_ = TurnEvents{};
    if (status_ != GameStatus::Playing) return false;

    if (action.type == ActionType::ToggleMod) {
        if (player_->toggleArmed(action.slot)) {
            const auto& slot = player_->slots()[action.slot];
            events_.message = slot.mod->name() + (slot.armed ? "已装备，将在下次扫描生效" : "已卸下");
        }
        return false; // 装备插件不消耗回合
    }
    const Vec2i before = player_->position();
    if (action.type == ActionType::Move && !level_.contains(before + toVec(action.direction)))
        return false; // 无效输入不消耗回合
    if (action.type == ActionType::PlaceTrap) {
        if (std::find(traps_.begin(), traps_.end(), before) != traps_.end()) {
            events_.message = "这里已有陷阱。";
            return false;
        }
        if (!player_->useTrap()) {
            events_.message = "没有可放置的陷阱。";
            return false;
        }
    }

    const bool solo = player_->soloTurns() > 0;
    // 1. 旧的闪光、回声衰减
    startTurn();
    // 2. 移墙回合先移墙，再执行玩家动作（扫描看到的是新地图）
    if (!solo && turns_.nextTurnShiftsWalls()) shiftWalls();
    turns_.advance(solo);

    // 3. 玩家行动
    switch (action.type) {
    case ActionType::Move: doMove(action.direction); break;
    case ActionType::Scan: doScan(); break;
    case ActionType::Wait: break;
    case ActionType::ToggleMod: break;
    case ActionType::PlaceTrap:
        traps_.push_back(before);
        events_.trapPlaced = true;
        events_.message = "已放置陷阱。";
        break;
    }

    // 4. 拾取和主动碰撞；站上打开的出口后，怪物不再行动。
    collectPickups();
    Hunter* hitOnEntry = nullptr;
    if (!solo && player_->position() != before) {
        for (auto& monster : monsters_) {
            if (monster->position() != player_->position()) continue;
            hitOnEntry = dynamic_cast<Hunter*>(monster.get());
            if (hitOnEntry) {
                hitPlayer(*hitOnEntry, hunterMood() == HunterMood::Furious ? 2 : 1);
                break;
            }
        }
    }
    events_.turnPassed = true;
    if (solo) player_->finishSoloTurn();
    if (!player_->isDead() && exitOpen_ && level_.cellAt(player_->position()).tile == Tile::Exit) {
        status_ = GameStatus::Won;
        events_.message = "你成功逃脱了！";
        return true;
    }

    // 5. 怪物行动、警报、碰撞
    if (!solo) updateMonsters(before, hitOnEntry);
    if (player_->isDead()) status_ = GameStatus::Lost;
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
    blocked.insert(blocked.end(), traps_.begin(), traps_.end());

    std::vector<Vec2i> targets = fragments_;
    for (Vec2i exit : level_.layout().exits) targets.push_back(exit);

    if (wallShifter_.shift(level_, player_->position(), blocked, targets, random_)) {
        level_.clearFlashes();
        events_.wallsShifted = true;
        events_.message = "墙体已经移动，原来的地图信息失效了。";
    }
}

void World::doMove(Direction d) {
    const Vec2i target = player_->position() + toVec(d);
    if (level_.isWall(target)) {
        level_.illuminate(target, Config::flashTurns);
        events_.bumped = true;
        events_.message = player_->soloTurns() > 0 ? "撞到了墙。" : "撞到了墙，附近的猎手听见了。";
        broadcastNoise({player_->position(), Config::collisionNoiseRadius});
        return;
    }
    player_->setPosition(target);
    if (level_.cellAt(target).tile == Tile::Exit) exitDiscovered_ = true;
}

void World::doScan() {
    PulseSpec pulse;
    pulse.origin = player_->position();
    player_->applyArmedMods(pulse); // 多态：每个已装备插件改写扫描参数
    lastScan_ = raycaster_.cast(level_, pulse);
    ++scans_;
    events_.scanned = true;

    for (Vec2i wall : lastScan_.illuminatedWalls) level_.illuminate(wall, Config::flashTurns);

    Grid<char> visited(level_.width(), level_.height(), 0);
    for (Vec2i p : lastScan_.visitedCells) visited[p] = 1;
    auto hit = [&](Vec2i p) { return level_.contains(p) && visited[p]; };

    for (const auto& m : monsters_) {
        if (!hit(m->position())) continue;
        const auto kind = dynamic_cast<const Warden*>(m.get()) ? MarkerKind::WardenEcho : MarkerKind::HunterEcho;
        addMarker(echoes_, m->position(), Config::echoTurns, kind);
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

    if (pulse.noisy && player_->soloTurns() == 0) {
        broadcastNoise({player_->position(), -1});
    } else {
        events_.silentScan = true;
        events_.message = "静默脉冲，没有人听见你。";
    }
}

void World::broadcastNoise(const NoiseEvent& noise) {
    if (player_->soloTurns() > 0) return;
    for (const auto& m : monsters_) m->onNoise(noise);
}

void World::collectPickups() {
    const Vec2i p = player_->position();
    const auto fragmentHere = std::find(fragments_.begin(), fragments_.end(), p);
    if (fragmentHere != fragments_.end()) {
        fragments_.erase(fragmentHere);
        const bool earnedTrap = player_->addFragment();
        events_.pickedFragment = true;
        events_.message = "已回收碎片 " + std::to_string(player_->fragments()) + "/" +
                          std::to_string(Config::requiredFragments) + "。";
        if (player_->fragments() >= Config::requiredFragments && !exitOpen_) {
            exitOpen_ = true;
            exitDiscovered_ = true;
            events_.exitOpened = true;
            events_.message = "全部碎片已回收，出口已经开启！";
        }
        if (earnedTrap) {
            events_.message += " 获得陷阱。";
        } else if (player_->progress().kind == CharacterKind::DemonHunter) {
            events_.message += player_->trapCount() >= Config::trapCapacity ? " 陷阱已满。" : " 装备栏已满。";
        }
    }

    for (auto it = items_.begin(); it != items_.end(); ++it) {
        if (it->position != p) continue;
        const ItemKind kind = it->kind;
        if (player_->addMod(makeMod(kind))) {
            items_.erase(it);
            events_.pickedItem = true;
            events_.message = "捡到" + modLabel(kind) + "插件，按对应数字键装备。";
        } else {
            events_.message = "背包已满。";
        }
        break;
    }
}

void World::updateMonsters(Vec2i playerBefore, const Hunter* hitOnEntry) {
    const Vec2i playerPos = player_->position();
    const bool playerMoved = playerPos != playerBefore;
    const HunterMood mood = hunterMood();
    bool alarm = false;
    for (auto& monster : monsters_) {
        if (events_.rescued || player_->isDead()) break;
        if (monster.get() == hitOnEntry) continue;
        const Vec2i previous = monster->position();
        if (auto* hunter = dynamic_cast<Hunter*>(monster.get())) {
            if (playerMoved && previous == playerPos) {
                hitPlayer(*hunter, mood == HunterMood::Furious ? 2 : 1);
                continue;
            }
            const int steps = hunter->startTurn(*this, mood);
            if (steps == 0 && previous == playerPos && !hunter->visibleFromTrap()) hitPlayer(*hunter, 1);
            for (int step = 0; step < steps; ++step) {
                const Vec2i from = hunter->position();
                hunter->moveOneStep(*this);
                if (hunter->position() != from && triggerTrap(*hunter)) break;
                if (hunter->position() == playerPos) {
                    hitPlayer(*hunter, 1);
                    break;
                }
            }
        } else {
            monster->update(*this);
            alarm = alarm || monster->raisedAlarm();
            const bool swapped = playerMoved && previous == playerPos && monster->position() == playerBefore;
            if (monster->position() == playerPos || swapped) hitPlayer(*monster, 1);
        }
    }

    if (alarm && !events_.rescued && !player_->isDead()) {
        broadcastNoise({playerPos, -1});
        events_.alarm = true;
        if (!events_.damaged && !events_.trapTriggered)
            events_.message = "守卫发现了你！所有猎手都知道你的位置。";
    }
}

void World::hitPlayer(Entity& monster, int damage) {
    monster.onCollideWithPlayer(farFloorCell(player_->position()));
    if (events_.damaged) return; // 同回合只结算一次伤害
    events_.damaged = true;
    events_.rescued = player_->takeDamage(damage);
    if (events_.rescued) {
        events_.message = "逃生者保命！剩余 1 点生命，获得 3 次独行。";
    } else {
        events_.message = player_->isDead() ? "你被抓住了。" : "你被抓住了！生命值 -" + std::to_string(damage);
    }
}

bool World::triggerTrap(Hunter& hunter) {
    const auto trap = std::find(traps_.begin(), traps_.end(), hunter.position());
    if (trap == traps_.end()) return false;
    traps_.erase(trap);
    const int turns = trapControlTurns(hunterMood());
    hunter.revealFromTrap(turns);
    events_.trapTriggered = true;
    if (!events_.damaged) {
        events_.message = turns > 0 ? "陷阱困住了猎手！" : "暴怒猎手已暴露，仍可行动！";
    }
    return turns > 0;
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
