#include "Audio.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>

namespace {

constexpr int kSampleRate = 48000;
constexpr int kMaxVoices = 24;
constexpr int kMaxSamples = 8192;      // 回调一次最多要这么多帧（约 170ms），够用
constexpr float kPi = 3.14159265358979f;

enum class Wave { Sine, Square, Triangle, Noise };

struct Voice {
    bool active = false;
    Wave wave = Wave::Sine;
    float f0 = 440.f;
    float f1 = 440.f;
    float duration = 0.1f;
    float delay = 0.f;
    float volume = 0.2f;
    float age = 0.f;          // 从 delay 开始算的"正在响"时长
    float phase = 0.f;
    uint32_t rng = 22222u;
};

struct SfxDef {
    Wave wave;
    float f0, f1;
    float duration;
    float volume;
    float delay;
};

// 音效配方表：一行一个音，改起来不用翻代码
const SfxDef kDefs[] = {
    {Wave::Square,   1250.f,  900.f, 0.045f, 0.10f, 0.f},   // Click
    {Wave::Triangle,  240.f,  480.f, 0.140f, 0.30f, 0.f},   // Place
    {Wave::Sine,      440.f,  900.f, 0.220f, 0.28f, 0.f},   // Upgrade
    {Wave::Triangle,  620.f,  300.f, 0.160f, 0.24f, 0.f},   // Sell
    {Wave::Square,   1050.f,  700.f, 0.045f, 0.06f, 0.f},   // ShootArrow
    {Wave::Sine,      150.f,   60.f, 0.180f, 0.32f, 0.f},   // ShootCannon
    {Wave::Sine,      880.f, 1500.f, 0.100f, 0.10f, 0.f},   // ShootMagic
    {Wave::Sine,     1900.f, 1350.f, 0.085f, 0.08f, 0.f},   // ShootIce
    {Wave::Triangle,  300.f,  170.f, 0.120f, 0.12f, 0.f},   // ShootTar
    {Wave::Noise,     800.f,  400.f, 0.060f, 0.10f, 0.f},   // Hit
    {Wave::Square,    210.f,   65.f, 0.420f, 0.35f, 0.f},   // Leak
    {Wave::Sine,      520.f,  780.f, 0.300f, 0.26f, 0.f},   // Wave
    {Wave::Sine,      523.f,  523.f, 0.130f, 0.24f, 0.00f}, // Victory 1
    {Wave::Sine,      659.f,  659.f, 0.130f, 0.24f, 0.13f}, // Victory 2
    {Wave::Sine,      784.f,  784.f, 0.130f, 0.24f, 0.26f}, // Victory 3
    {Wave::Sine,     1046.f, 1046.f, 0.360f, 0.26f, 0.40f}, // Victory 4
    {Wave::Sine,      400.f,  400.f, 0.200f, 0.24f, 0.00f}, // Defeat 1
    {Wave::Sine,      330.f,  330.f, 0.220f, 0.24f, 0.18f}, // Defeat 2
    {Wave::Sine,      260.f,  200.f, 0.480f, 0.26f, 0.38f}, // Defeat 3
};

SDL_AudioStream* g_stream = nullptr;
std::mutex g_mutex;
Voice g_voices[kMaxVoices];
float g_masterVolume = 0.7f;
Uint64 g_lastPlay[32] = {0};
bool g_ready = false;

// 每个音效的最小间隔：塔一多，开火声会糊成一锅粥，限一下流
float minGapFor(Sfx s) {
    switch (s) {
        case Sfx::ShootArrow: case Sfx::ShootCannon: case Sfx::ShootMagic:
        case Sfx::ShootIce: case Sfx::ShootTar: return 0.065f;
        case Sfx::Hit: return 0.03f;
        default: return 0.f;
    }
}

void startVoice(const SfxDef& d, float volScale) {
    for (auto& v : g_voices) {
        if (v.active) continue;
        v.active = true;
        v.wave = d.wave;
        v.f0 = d.f0;
        v.f1 = d.f1;
        v.duration = d.duration;
        v.delay = d.delay;
        v.volume = d.volume * volScale * g_masterVolume;
        v.age = 0.f;
        v.phase = 0.f;
        v.rng = (uint32_t)(SDL_GetTicks() * 2654435761u) | 1u;
        return;
    }
}

inline float oscillator(Wave w, float phase) {
    float p = phase - std::floor(phase);   // 0~1
    switch (w) {
        case Wave::Sine:     return std::sin(p * 2.f * kPi);
        case Wave::Square:   return p < 0.5f ? 1.f : -1.f;
        case Wave::Triangle: return 4.f * std::fabs(p - 0.5f) - 1.f;
        case Wave::Noise:    return 0.f;   // 噪声单独走 rng
    }
    return 0.f;
}

// SDL 音频线程回调：要多少字节就现场合成多少
void SDLCALL audioCallback(void*, SDL_AudioStream* stream, int additionalAmount, int) {
    if (additionalAmount <= 0) return;
    int frames = additionalAmount / (int)sizeof(float);
    if (frames > kMaxSamples) frames = kMaxSamples;

    static float mixBuf[kMaxSamples];
    std::memset(mixBuf, 0, sizeof(float) * (size_t)frames);

    std::unique_lock<std::mutex> lock(g_mutex, std::try_to_lock);
    if (!lock.owns_lock()) {   // 主线程正在改发声表 → 这口先给静音，别卡音频线程
        SDL_PutAudioStreamData(stream, mixBuf, frames * (int)sizeof(float));
        return;
    }

    const float dt = 1.f / (float)kSampleRate;
    for (auto& v : g_voices) {
        if (!v.active) continue;
        if (v.delay > 0.f) {
            v.delay -= dt;
            if (v.delay > 0.f) continue;
        }

        for (int i = 0; i < frames; ++i) {
            float u = v.age / v.duration;
            if (u >= 1.f) { v.active = false; break; }

            float f = v.f0 + (v.f1 - v.f0) * u;
            v.phase += f * dt;
            float s;
            if (v.wave == Wave::Noise) {
                // xorshift 白噪 + 一点低通感（和上一帧平均）
                v.rng ^= v.rng << 13; v.rng ^= v.rng >> 17; v.rng ^= v.rng << 5;
                s = ((float)(v.rng & 0xFFFF) / 32768.f) - 1.f;
                s *= (1.f - u * 0.8f);
            } else {
                s = oscillator(v.wave, v.phase);
            }

            // 包络：起音 5ms，收尾 30% 渐弱
            float env = 1.f;
            if (v.age < 0.005f) env = v.age / 0.005f;
            if (u > 0.7f) env *= (1.f - u) / 0.3f;
            mixBuf[i] += s * env * v.volume;
            v.age += dt;
        }
    }
    lock.unlock();

    // 软限幅，避免多音叠加爆音
    for (int i = 0; i < frames; ++i) mixBuf[i] = std::tanh(mixBuf[i] * 1.2f) * 0.9f;

    SDL_PutAudioStreamData(stream, mixBuf, frames * (int)sizeof(float));
}

} // namespace

bool Audio::init() {
    if (g_ready) return true;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_Log("[Audio] 音频子系统启动失败（静音模式）: %s", SDL_GetError());
        return false;
    }
    SDL_AudioSpec spec{SDL_AUDIO_F32, 1, kSampleRate};
    g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec,
                                         audioCallback, nullptr);
    if (!g_stream) {
        SDL_Log("[Audio] 打不开播放设备（静音模式）: %s", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }
    SDL_ResumeAudioStreamDevice(g_stream);
    g_ready = true;
    return true;
}

void Audio::shutdown() {
    if (g_stream) {
        SDL_DestroyAudioStream(g_stream);   // 会一并关掉 OpenAudioDeviceStream 开的设备
        g_stream = nullptr;
    }
    if (g_ready) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        g_ready = false;
    }
}

bool Audio::isReady() { return g_ready; }

void Audio::play(Sfx sfx, float volumeScale) {
    if (!g_ready || g_masterVolume <= 0.001f) return;

    float gap = minGapFor(sfx);
    int idx = (int)sfx;
    Uint64 now = SDL_GetTicks();
    if (gap > 0.f && now - g_lastPlay[idx] < (Uint64)(gap * 1000.f)) return;
    g_lastPlay[idx] = now;

    std::lock_guard<std::mutex> lock(g_mutex);

    if (sfx == Sfx::Victory) {
        for (int i = 12; i <= 15; ++i) startVoice(kDefs[i], volumeScale);
        return;
    }
    if (sfx == Sfx::Defeat) {
        for (int i = 16; i <= 18; ++i) startVoice(kDefs[i], volumeScale);
        return;
    }
    startVoice(kDefs[idx], volumeScale);
}

void Audio::setVolume(float v) {
    g_masterVolume = std::clamp(v, 0.f, 1.f);
}

float Audio::getVolume() { return g_masterVolume; }
