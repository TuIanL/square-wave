#pragma once

#include "core/Scene.h"

#include <string>
#include <vector>

namespace square_wave {

class MenuScene : public Scene {
public:
    explicit MenuScene(Game& game, int selected = 0);

    void update(float dt) override;
    void render() const override;

private:
    int selected_ = 0;
    std::vector<std::string> names_;
    std::string error_;
};

} // namespace square_wave
