#pragma once

#include "core/Scene.h"

#include <string>

namespace square_wave {

class ResultScene : public Scene {
public:
    struct Stats {
        int level = 0;
        std::string levelName;
        bool won = false;
        int turns = 0;
        int scans = 0;
        int hp = 0;
    };

    ResultScene(Game& game, Stats stats);

    void update(float dt) override;
    void render() const override;

private:
    Stats stats_;
    int score_ = 0;
    char rank_ = '-';
    bool newBest_ = false;
};

} // namespace square_wave
