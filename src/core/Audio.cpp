#include "core/Audio.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <vector>

namespace square_wave {

namespace {

constexpr int kRate = 22050;

// 一段音符：频率从 f0 线性滑到 f1，volume 线性衰减。frequency<=0 表示噪声。
struct Note {
    float seconds;
    float f0;
    float f1;
    float volume;
};

Sound synth(const std::vector<Note>& notes) {
    std::vector<std::int16_t> samples;
    float phase = 0.0f;
    unsigned noise = 12345u;
    for (const Note& n : notes) {
        const int count = static_cast<int>(n.seconds * kRate);
        for (int i = 0; i < count; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(count);
            const float envelope = n.volume * (1.0f - t) * std::fmin(1.0f, static_cast<float>(i) / 80.0f);
            float value;
            if (n.f0 <= 0.0f) {
                noise = noise * 1103515245u + 12345u;
                value = static_cast<float>((noise >> 16) & 0x7fff) / 16384.0f - 1.0f;
            } else {
                const float f = n.f0 + (n.f1 - n.f0) * t;
                phase += f / static_cast<float>(kRate);
                phase -= std::floor(phase);
                value = phase < 0.5f ? 1.0f : -1.0f; // 方波
            }
            samples.push_back(static_cast<std::int16_t>(value * envelope * 9000.0f));
        }
    }

    Wave wave{};
    wave.frameCount = static_cast<unsigned int>(samples.size());
    wave.sampleRate = kRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = MemAlloc(static_cast<unsigned int>(samples.size() * sizeof(std::int16_t)));
    std::copy(samples.begin(), samples.end(), static_cast<std::int16_t*>(wave.data));
    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return sound;
}

} // namespace

SoundBank::SoundBank() {
    InitAudioDevice();
    ready_ = IsAudioDeviceReady();
    if (!ready_) return;

    auto at = [&](Sfx id) -> Sound& { return sounds_[static_cast<std::size_t>(id)]; };
    at(Sfx::Scan) = synth({{0.28f, 980.0f, 180.0f, 0.9f}});
    at(Sfx::SilentScan) = synth({{0.22f, 1600.0f, 900.0f, 0.25f}});
    at(Sfx::Bump) = synth({{0.09f, 90.0f, 70.0f, 0.9f}});
    at(Sfx::Pickup) = synth({{0.06f, 523.0f, 523.0f, 0.7f}, {0.06f, 659.0f, 659.0f, 0.7f}, {0.10f, 784.0f, 784.0f, 0.7f}});
    at(Sfx::Hurt) = synth({{0.30f, 0.0f, 0.0f, 0.9f}});
    at(Sfx::Shift) = synth({{0.70f, 55.0f, 40.0f, 1.0f}});
    at(Sfx::Alarm) = synth({{0.12f, 880.0f, 880.0f, 0.6f}, {0.12f, 587.0f, 587.0f, 0.6f},
                            {0.12f, 880.0f, 880.0f, 0.6f}, {0.12f, 587.0f, 587.0f, 0.6f}});
    at(Sfx::Win) = synth({{0.10f, 392.0f, 392.0f, 0.7f}, {0.10f, 523.0f, 523.0f, 0.7f},
                          {0.10f, 659.0f, 659.0f, 0.7f}, {0.35f, 784.0f, 784.0f, 0.8f}});
    at(Sfx::Lose) = synth({{0.18f, 330.0f, 300.0f, 0.7f}, {0.18f, 262.0f, 240.0f, 0.7f}, {0.40f, 196.0f, 120.0f, 0.8f}});
    at(Sfx::Select) = synth({{0.05f, 1200.0f, 1200.0f, 0.4f}});
}

SoundBank::~SoundBank() {
    if (!ready_) return;
    for (Sound& s : sounds_) UnloadSound(s);
    CloseAudioDevice();
}

void SoundBank::play(Sfx id) {
    if (!ready_) return;
    PlaySound(sounds_[static_cast<std::size_t>(id)]);
}

} // namespace square_wave
