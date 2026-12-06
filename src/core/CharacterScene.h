#pragma once

#include "common/Types.h"
#include "core/Scene.h"

#include <string>

namespace square_wave {

class CharacterScene final : public Scene {
public:
    CharacterScene(Game& game, int level, std::string levelName);
    void update(float dt) override;
    void render() const override;

private:
    int level_;
    std::string levelName_;
    CharacterKind selected_ = CharacterKind::Survivor;
    std::string error_;
};

} // namespace square_wave
