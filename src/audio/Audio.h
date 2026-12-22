#pragma once

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <vector>

namespace cw::audio {

/// Basic sound effects (Phase 5). Every effect is synthesized procedurally at
/// startup, so the game needs no audio assets.
enum class SoundEffect {
    PlayerShot = 0,
    EnemyShot,
    EnemyHit,
    EnemyDestroyed,
    PlayerHit,
    PlayerDestroyed,
    WaveStart,
    WaveClear,
    GameOver,
    Pickup,
    Overheat,
    // Phase 6d-2B: bonus courier encounter (Orivyn Relay) and Drift Cache.
    CourierEnter,
    CourierShot,
    CourierWarning,
    CourierDestroyed,
    CourierEscape,
    // Phase 6d-2C: Keldrax Sentry.
    SentinelEnter,
    SentinelArmorHit,
    SentinelCharge,
    SentinelBurst,
    SentinelVent,
    SentinelDestroyed,
    Count,
};

constexpr int kSoundEffectCount = static_cast<int>(SoundEffect::Count);

const char* soundEffectName(SoundEffect effect) noexcept;

/// Deterministic procedural PCM synthesis: mono float samples in [-1, 1] for
/// every SoundEffect, generated from oscillators and filtered noise.
class SoundBank final {
public:
    void generate(int sampleRate);
    const std::vector<float>& samples(SoundEffect effect) const noexcept;
    int sampleRate() const noexcept { return sampleRate_; }

private:
    std::vector<std::vector<float>> buffers_;
    int sampleRate_ = 0;
};

/// Thread-safe software mixer. Active one-shot voices are mixed into
/// interleaved stereo signed-16-bit output, which the platform audio backend
/// pulls from its audio callback. SDL-free so it can be unit-tested.
class AudioMixer final {
public:
    AudioMixer() = default;

    void initialize(int sampleRate = 44100, int maxVoices = 16);
    void shutdown() noexcept;
    bool isInitialized() const noexcept;
    int sampleRate() const noexcept;

    /// Starts a one-shot voice. Silently ignored when uninitialized or when
    /// the voice limit is reached (the oldest voice is recycled).
    void play(SoundEffect effect, float gain = 1.0f) noexcept;

    /// Renders `frames` stereo S16 samples into `stereoOut` (2 * frames
    /// values) and advances all active voices. Real-time safe: no allocations.
    void mix(std::int16_t* stereoOut, int frames) noexcept;

    void setMasterVolume(float volume) noexcept;
    float masterVolume() const noexcept;
    int activeVoices() const noexcept;
    int maxVoices() const noexcept;
    void stopAll() noexcept;

private:
    struct Voice {
        SoundEffect effect = SoundEffect::PlayerShot;
        std::size_t cursor = 0;
        float gain = 1.0f;
    };

    mutable std::mutex mutex_;
    SoundBank bank_;
    std::vector<Voice> voices_;
    int sampleRate_ = 0;
    int maxVoices_ = 16;
    float masterVolume_ = 1.0f;
    bool initialized_ = false;
};

}  // namespace cw::audio
