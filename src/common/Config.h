#pragma once

// 所有可调数值集中在这里，调手感只改这里。
namespace square_wave::Config {

inline constexpr int mapWidth = 25;
inline constexpr int mapHeight = 17;
inline constexpr int cellPixels = 32;
inline constexpr int hudHeight = 104;

inline constexpr int startingHp = 3;
inline constexpr int requiredFragments = 3;
inline constexpr int inventorySlots = 3;

inline constexpr int pulseRadius = 6;
inline constexpr int flashTurns = 3;     // 被照亮的墙显示的回合数
inline constexpr int glintTurns = 3;     // 碎片、道具、出口被射线扫过后闪光的回合数
inline constexpr int echoTurns = 1;      // 怪物回声只显示到玩家下一次行动
inline constexpr int stunTurns = 2;      // 眩晕：跳过接下来 N 次行动

inline constexpr int wallShiftInterval = 15;
inline constexpr int wallShiftWarningTurns = 2;
inline constexpr int wallShiftChancePercent = 30;

inline constexpr int collisionNoiseRadius = 3; // 撞墙噪声半径

inline constexpr int hunterSearchTurns = 5;
inline constexpr int hunterCalmMovePercent = 50;
inline constexpr int hunterAngryTurn = 30;
inline constexpr int hunterFuriousTurn = 90;
inline constexpr int survivorSoloTurns = 3;
inline constexpr int trapCapacity = 2;
inline constexpr int wardenSightRange = 3;
inline constexpr int wardenMoveInterval = 2;    // 守卫每 N 回合走一格
inline constexpr int wardenCollisionStun = 3;   // 守卫撞到玩家后自己发呆的回合数
inline constexpr int knockbackMinDistance = 8;  // 猎手抓到玩家后被弹开的最小距离

inline constexpr int damageModCharges = 2;
inline constexpr int pierceModCharges = 2;
inline constexpr int silentModCharges = 3;

} // namespace square_wave::Config
