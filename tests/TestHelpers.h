#pragma once

#include "entity/WorldView.h"
#include "world/Level.h"
#include "world/LevelLoader.h"

#include <string>

namespace test {

inline square_wave::Level parseLevel(const std::string& text) { return square_wave::LevelLoader{}.parse(text); }

inline std::string assetPath(const std::string& relative) { return std::string(SQUARE_WAVE_ASSETS) + "/" + relative; }

// 测试用的假世界：给实体一个地图和一个可控的玩家位置。
class FakeView : public square_wave::WorldView {
public:
    FakeView(const square_wave::Level& level, square_wave::Vec2i player) : level_(level), player_(player) {}

    bool contains(square_wave::Vec2i p) const override { return level_.contains(p); }
    bool isWall(square_wave::Vec2i p) const override { return level_.isWall(p); }
    bool canSeePlayer(square_wave::Vec2i origin, square_wave::Direction facing, int range) const override {
        square_wave::Vec2i p = origin;
        for (int i = 0; i < range; ++i) {
            p += square_wave::toVec(facing);
            if (level_.isWall(p)) return false;
            if (p == player_) return true;
        }
        return false;
    }
    int randomInt(int lo, int /*hi*/) const override { return lo; } // 可预测

    void setPlayer(square_wave::Vec2i p) { player_ = p; }

private:
    const square_wave::Level& level_;
    square_wave::Vec2i player_;
};

} // namespace test
