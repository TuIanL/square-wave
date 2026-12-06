#pragma once

#include "core/Scene.h"
#include "game/World.h"

#include <raylib.h>

#include <memory>
#include <string>

namespace square_wave {

class GameScene : public Scene {
public:
    GameScene(Game& game, int levelIndex, CharacterProgress progress);

    void update(float dt) override;
    void render() const override;

private:
    void handleInput();
    void perform(const Action& action);
    void react(const TurnEvents& events);
    void setMessage(const std::string& text, Color color);

    void drawBoard() const;
    void drawWalls() const;
    void drawMarkers() const;
    void drawPlayer() const;
    void drawPulse() const;
    void drawHud() const;
    void drawOverlays() const;
    void drawHelp() const;

    int levelIndex_;
    CharacterProgress levelEntry_;
    std::unique_ptr<World> world_;

    // 表现层的动画状态（和游戏逻辑无关）
    float pulseAge_ = 99.0f;
    Vec2i pulseOrigin_;
    Color pulseColor_{};
    float bumpAge_ = 99.0f;
    Vec2i bumpCell_;
    float shake_ = 0.0f;
    float hurtFlash_ = 0.0f;
    float alarmFlash_ = 0.0f;
    float shiftFlash_ = 0.0f;
    float introTime_ = 0.0f;
    float endTimer_ = 0.0f;
    bool showHelp_ = false;
    bool reveal_ = false; // F1 调试：显示整张地图

    std::string message_;
    Color messageColor_{};
    float messageAge_ = 0.0f;
};

} // namespace square_wave
