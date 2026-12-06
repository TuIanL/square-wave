#pragma once

#include "common/Config.h"

namespace square_wave {

// 只负责回合计数和周期判断，不管流程（流程由 World 负责）。
class TurnManager {
public:
    int turn() const { return turn_; }
    void advance(bool solo = false) {
        ++turn_;
        if (!solo) ++regularTurn_;
    }

    // 即将执行的回合编号（从 1 开始）是否是移墙回合。
    bool isShiftTurn(int turnNumber) const {
        return turnNumber > 0 && turnNumber % Config::wallShiftInterval == 0;
    }
    bool nextTurnShiftsWalls() const { return isShiftTurn(regularTurn_ + 1); }

    // 距离下一次移墙还剩几次行动（1 表示下一次行动就会移墙）。
    int actionsUntilShift() const {
        return Config::wallShiftInterval - (regularTurn_ % Config::wallShiftInterval);
    }
    bool shouldWarn() const { return actionsUntilShift() <= Config::wallShiftWarningTurns; }

private:
    int turn_ = 0;
    int regularTurn_ = 0;
};

} // namespace square_wave
