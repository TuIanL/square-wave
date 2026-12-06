#pragma once

#include "core/Audio.h"
#include "core/Renderer.h"
#include "core/SaveData.h"
#include "core/Scene.h"

#include <memory>
#include <string>

namespace square_wave {

// RAII：构造时打开窗口，析构时关闭。
class WindowContext {
public:
    WindowContext(int width, int height, const char* title);
    ~WindowContext();
    WindowContext(const WindowContext&) = delete;
    WindowContext& operator=(const WindowContext&) = delete;
};

// 程序总控：持有当前场景，驱动主循环的每一帧。
class Game {
public:
    Game();
    ~Game();

    void frame();
    bool running() const;
    void quit() { quit_ = true; }

    // 切换场景在本帧结束后生效，避免场景在自己的 update() 里被销毁。
    void changeScene(std::unique_ptr<Scene> next) { pending_ = std::move(next); }

    SoundBank& sound() { return sound_; }
    SaveData& save() { return save_; }
    std::string levelPath(int index) const;
    static constexpr int levelCount() { return 3; }
    float time() const { return time_; }

private:
    WindowContext window_; // 必须最先构造、最后析构
    std::string assetDir_;
    gfx::FontContext font_;
    SoundBank sound_;
    SaveData save_;
    std::unique_ptr<Scene> scene_;
    std::unique_ptr<Scene> pending_;
    float time_ = 0.0f;
    bool quit_ = false;
};

} // namespace square_wave
