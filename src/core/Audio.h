#pragma once

#include <raylib.h>

#include <array>

namespace square_wave {

enum class Sfx { Scan, SilentScan, Bump, Pickup, Hurt, Shift, Alarm, Win, Lose, Select, Count };

// 音效全部用代码合成（方波！），不需要音频文件。
// RAII：构造时初始化音频设备并生成音效，析构时释放。
class SoundBank {
public:
    SoundBank();
    ~SoundBank();
    SoundBank(const SoundBank&) = delete;
    SoundBank& operator=(const SoundBank&) = delete;

    void play(Sfx id);

private:
    bool ready_ = false;
    std::array<Sound, static_cast<std::size_t>(Sfx::Count)> sounds_{};
};

} // namespace square_wave
