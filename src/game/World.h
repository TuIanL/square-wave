#pragma once

#include "common/Types.h"
#include "entity/Entity.h"
#include "entity/Player.h"
#include "entity/TurnManager.h"
#include "entity/WorldView.h"
#include "world/Level.h"
#include "world/Raycaster.h"
#include "world/WallShifter.h"

#include <memory>
#include <random>
#include <string>
#include <vector>

namespace square_wave {

// 一回合里发生了什么，给表现层播放动画和提示用。
struct TurnEvents {
    bool turnPassed = false;
    bool scanned = false;
    bool silentScan = false;
    bool bumped = false;
    bool wallsShifted = false;
    bool alarm = false;
    bool damaged = false;
    bool pickedFragment = false;
    bool pickedItem = false;
    bool exitOpened = false;
    std::string message;
};

// 带剩余回合数的标记（回声、闪光）。
struct Marker {
    Vec2i position;
    int turns = 0;
};

struct ItemOnGround {
    Vec2i position;
    ItemKind kind;
};

// 游戏逻辑的唯一调度者：按固定顺序执行回合、广播噪声、判定胜负。
// 不依赖 raylib，可以脱离窗口单独测试。
class World : public WorldView {
public:
    World(Level level, unsigned seed);

    // WorldView：实体可以用的只读查询
    bool contains(Vec2i p) const override { return level_.contains(p); }
    bool isWall(Vec2i p) const override { return level_.isWall(p); }
    bool canSeePlayer(Vec2i origin, Direction facing, int range) const override;
    int randomInt(int lo, int hi) const override;

    // 执行玩家的一次输入。返回是否推进了一个回合（无效输入、切换插件不推进）。
    bool act(const Action& action);

    const Level& level() const { return level_; }
    const Player& player() const { return player_; }
    const std::vector<std::unique_ptr<Entity>>& monsters() const { return monsters_; }
    const std::vector<Vec2i>& fragments() const { return fragments_; }
    const std::vector<ItemOnGround>& items() const { return items_; }
    const std::vector<Marker>& echoes() const { return echoes_; }
    const std::vector<Marker>& glints() const { return glints_; }
    const ScanResult& lastScan() const { return lastScan_; }
    const TurnEvents& lastEvents() const { return events_; }

    bool exitOpen() const { return exitOpen_; }
    bool exitDiscovered() const { return exitDiscovered_; }
    GameStatus status() const { return status_; }
    int turn() const { return turns_.turn(); }
    int scans() const { return scans_; }
    int actionsUntilShift() const { return turns_.actionsUntilShift(); }
    bool shiftWarning() const { return turns_.shouldWarn(); }

private:
    void startTurn();
    void shiftWalls();
    void doMove(Direction d);
    void doScan();
    void broadcastNoise(const NoiseEvent& noise);
    void collectPickups();
    void updateMonsters(Vec2i playerBefore);
    Vec2i farFloorCell(Vec2i awayFrom);

    Level level_;
    Player player_;
    std::vector<std::unique_ptr<Entity>> monsters_;
    std::vector<Vec2i> fragments_;
    std::vector<ItemOnGround> items_;
    std::vector<Marker> echoes_;
    std::vector<Marker> glints_;
    TurnManager turns_;
    Raycaster raycaster_;
    WallShifter wallShifter_;
    ScanResult lastScan_;
    TurnEvents events_;
    mutable std::mt19937 random_;

    GameStatus status_ = GameStatus::Playing;
    bool exitOpen_ = false;
    bool exitDiscovered_ = false;
    int scans_ = 0;
};

} // namespace square_wave
