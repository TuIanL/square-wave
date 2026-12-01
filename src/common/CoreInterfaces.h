#pragma once

#include "common/EntityInterfaces.h"
#include "common/WorldInterfaces.h"

namespace square_wave {

class World : public WorldView {
public:
    bool contains(Vec2i position) const override;
    bool isWall(Vec2i position) const override;
    bool canSeePlayer(Vec2i origin, Direction direction, int range) const override;

    void advanceTurn(const Action& action);
    void broadcastNoise(const NoiseEvent& noise);
    GameStatus status() const;
};

class Scene {
public:
    virtual ~Scene() = default;
    virtual void update() = 0;
    virtual void render() const = 0;
};

class MenuScene;
class GameScene;
class ResultScene;
class Renderer;
class Hud;
class ResourceCache;

}
