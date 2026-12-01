#pragma once

namespace square_wave {

class Game;

// 场景抽象基类（状态模式）：主循环只调用 update() / render()，
// 菜单、游戏、结算各自实现。
class Scene {
public:
    explicit Scene(Game& game) : game_(game) {}
    virtual ~Scene() = default;

    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    virtual void update(float dt) = 0;
    virtual void render() const = 0;

protected:
    Game& game_;
};

} // namespace square_wave
