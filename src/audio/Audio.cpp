#include "audio/Audio.h"

#include <algorithm>
#include <cmath>

namespace cw::audio {
namespace {

constexpr float kTwoPi = 6.28318530718f;

enum class Waveform {
    Sine,
    Square,
    Triangle,
    Saw,
};

float oscillator(Waveform waveform, float phaseCycles) {
    const float wrapped = phaseCycles - std::floor(phaseCycles);
    switch (waveform) {
        case Waveform::Sine:
            return std::sin(wrapped * kTwoPi);
        case Waveform::Square:
            return wrapped < 0.5f ? 1.0f : -1.0f;
        case Waveform::Triangle:
            return 4.0f * std::fabs(wrapped - 0.5f) - 1.0f;
        case Waveform::Saw:
            return 2.0f * wrapped - 1.0f;
    }
    return 0.0f;
}

/// Small deterministic noise source (LCG) so generated buffers are identical
/// on every run and every platform.
struct NoiseSource {
    std::uint32_t state = 0x1234567u;

    float next() noexcept {
        state = state * 1664525u + 1013904223u;
        const float value = static_cast<float>((state >> 8) & 0xFFFFu) / 32768.0f;
        return value - 1.0f;
    }
};

std::vector<float> makeBuffer(int sampleRate, float seconds) {
    const int frames = std::max(1, static_cast<int>(std::lround(seconds * sampleRate)));
    return std::vector<float>(static_cast<std::size_t>(frames), 0.0f);
}

/// Adds a frequency-sweeping tone with a fast attack and exponential decay.
void addTone(std::vector<float>& buffer, int sampleRate, float startSeconds, float durationSeconds,
             float startFrequency, float endFrequency, float amplitude, Waveform waveform,
             float decay) {
    const int start = static_cast<int>(std::lround(startSeconds * sampleRate));
    if (start >= static_cast<int>(buffer.size()) || durationSeconds <= 0.0f) {
        return;
    }
    const int count = std::min(static_cast<int>(std::lround(durationSeconds * sampleRate)),
                               static_cast<int>(buffer.size()) - start);
    float phase = 0.0f;
    for (int i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(count);
        const float frequency = startFrequency + (endFrequency - startFrequency) * t;
        phase += frequency / static_cast<float>(sampleRate);
        const float attack = std::min(1.0f, static_cast<float>(i) / (0.004f * sampleRate));
        const float envelope = attack * (1.0f - t) * std::exp(-decay * t);
        buffer[static_cast<std::size_t>(start + i)] +=
            oscillator(waveform, phase) * amplitude * envelope;
    }
}

/// Adds a decaying noise burst (explosions, hits, thrust-like grit).
void addNoise(std::vector<float>& buffer, int sampleRate, float startSeconds,
              float durationSeconds, float amplitude, float decay, NoiseSource& noise) {
    const int start = static_cast<int>(std::lround(startSeconds * sampleRate));
    if (start >= static_cast<int>(buffer.size()) || durationSeconds <= 0.0f) {
        return;
    }
    const int count = std::min(static_cast<int>(std::lround(durationSeconds * sampleRate)),
                               static_cast<int>(buffer.size()) - start);
    float smoothed = 0.0f;
    for (int i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(count);
        const float attack = std::min(1.0f, static_cast<float>(i) / (0.003f * sampleRate));
        const float envelope = attack * (1.0f - t) * std::exp(-decay * t);
        // One-pole low-pass takes the harsh edge off the raw noise.
        smoothed = smoothed * 0.55f + noise.next() * 0.45f;
        buffer[static_cast<std::size_t>(start + i)] += smoothed * amplitude * envelope;
    }
}

void clampBuffer(std::vector<float>& buffer) {
    for (float& sample : buffer) {
        sample = std::clamp(sample, -1.0f, 1.0f);
    }
}

}  // namespace

const char* soundEffectName(SoundEffect effect) noexcept {
    switch (effect) {
        case SoundEffect::PlayerShot:
            return "player_shot";
        case SoundEffect::EnemyShot:
            return "enemy_shot";
        case SoundEffect::EnemyHit:
            return "enemy_hit";
        case SoundEffect::EnemyDestroyed:
            return "enemy_destroyed";
        case SoundEffect::PlayerHit:
            return "player_hit";
        case SoundEffect::PlayerDestroyed:
            return "player_destroyed";
        case SoundEffect::WaveStart:
            return "wave_start";
        case SoundEffect::WaveClear:
            return "wave_clear";
        case SoundEffect::GameOver:
            return "game_over";
        case SoundEffect::Pickup:
            return "pickup";
        case SoundEffect::Overheat:
            return "overheat";
        case SoundEffect::CourierEnter:
            return "courier_enter";
        case SoundEffect::CourierShot:
            return "courier_shot";
        case SoundEffect::CourierWarning:
            return "courier_warning";
        case SoundEffect::CourierDestroyed:
            return "courier_destroyed";
        case SoundEffect::CourierEscape:
            return "courier_escape";
        case SoundEffect::SentinelEnter:
            return "sentinel_enter";
        case SoundEffect::SentinelArmorHit:
            return "sentinel_armor_hit";
        case SoundEffect::SentinelCharge:
            return "sentinel_charge";
        case SoundEffect::SentinelBurst:
            return "sentinel_burst";
        case SoundEffect::SentinelVent:
            return "sentinel_vent";
        case SoundEffect::SentinelDestroyed:
            return "sentinel_destroyed";
        case SoundEffect::Count:
            break;
    }
    return "unknown";
}

// --- SoundBank ---------------------------------------------------------------

void SoundBank::generate(int sampleRate) {
    sampleRate_ = sampleRate > 0 ? sampleRate : 44100;
    const int rate = sampleRate_;
    buffers_.assign(static_cast<std::size_t>(kSoundEffectCount), {});

    auto bufferFor = [&](float seconds) { return makeBuffer(rate, seconds); };

    // Player shot: bright falling chirp.
    {
        std::vector<float> buffer = bufferFor(0.10f);
        addTone(buffer, rate, 0.0f, 0.10f, 920.0f, 420.0f, 0.34f, Waveform::Square, 2.6f);
        addTone(buffer, rate, 0.0f, 0.08f, 460.0f, 210.0f, 0.16f, Waveform::Sine, 3.0f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::PlayerShot)] = std::move(buffer);
    }

    // Enemy shot: lower, darker falling saw.
    {
        std::vector<float> buffer = bufferFor(0.14f);
        addTone(buffer, rate, 0.0f, 0.14f, 280.0f, 150.0f, 0.28f, Waveform::Saw, 2.0f);
        addTone(buffer, rate, 0.0f, 0.10f, 140.0f, 90.0f, 0.14f, Waveform::Square, 2.4f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::EnemyShot)] = std::move(buffer);
    }

    // Enemy hit: short click with a tiny noise tick.
    {
        NoiseSource noise;
        std::vector<float> buffer = bufferFor(0.07f);
        addTone(buffer, rate, 0.0f, 0.06f, 640.0f, 460.0f, 0.22f, Waveform::Triangle, 3.0f);
        addNoise(buffer, rate, 0.0f, 0.06f, 0.30f, 4.0f, noise);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::EnemyHit)] = std::move(buffer);
    }

    // Enemy destroyed: noise burst plus a descending thump.
    {
        NoiseSource noise;
        std::vector<float> buffer = bufferFor(0.38f);
        addNoise(buffer, rate, 0.0f, 0.38f, 0.46f, 2.4f, noise);
        addTone(buffer, rate, 0.0f, 0.32f, 330.0f, 62.0f, 0.32f, Waveform::Saw, 2.0f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::EnemyDestroyed)] = std::move(buffer);
    }

    // Player hit: low buzz and noise.
    {
        NoiseSource noise;
        std::vector<float> buffer = bufferFor(0.22f);
        addTone(buffer, rate, 0.0f, 0.22f, 190.0f, 72.0f, 0.40f, Waveform::Square, 2.0f);
        addNoise(buffer, rate, 0.0f, 0.20f, 0.30f, 3.0f, noise);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::PlayerHit)] = std::move(buffer);
    }

    // Player destroyed: long falling sweep with heavy noise.
    {
        NoiseSource noise;
        std::vector<float> buffer = bufferFor(0.65f);
        addTone(buffer, rate, 0.0f, 0.62f, 430.0f, 42.0f, 0.38f, Waveform::Saw, 1.7f);
        addNoise(buffer, rate, 0.0f, 0.65f, 0.44f, 2.0f, noise);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::PlayerDestroyed)] = std::move(buffer);
    }

    // Wave start: rising three-note arpeggio.
    {
        std::vector<float> buffer = bufferFor(0.48f);
        addTone(buffer, rate, 0.00f, 0.20f, 440.0f, 440.0f, 0.28f, Waveform::Triangle, 1.4f);
        addTone(buffer, rate, 0.12f, 0.20f, 554.0f, 554.0f, 0.28f, Waveform::Triangle, 1.4f);
        addTone(buffer, rate, 0.24f, 0.22f, 659.0f, 659.0f, 0.30f, Waveform::Triangle, 1.2f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::WaveStart)] = std::move(buffer);
    }

    // Wave clear: brighter four-note fanfare.
    {
        std::vector<float> buffer = bufferFor(0.62f);
        addTone(buffer, rate, 0.00f, 0.20f, 523.0f, 523.0f, 0.28f, Waveform::Triangle, 1.2f);
        addTone(buffer, rate, 0.11f, 0.20f, 659.0f, 659.0f, 0.28f, Waveform::Triangle, 1.2f);
        addTone(buffer, rate, 0.22f, 0.20f, 784.0f, 784.0f, 0.30f, Waveform::Triangle, 1.2f);
        addTone(buffer, rate, 0.33f, 0.26f, 1047.0f, 1047.0f, 0.32f, Waveform::Triangle, 1.0f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::WaveClear)] = std::move(buffer);
    }

    // Game over: descending three-note phrase.
    {
        std::vector<float> buffer = bufferFor(0.85f);
        addTone(buffer, rate, 0.00f, 0.28f, 392.0f, 392.0f, 0.30f, Waveform::Saw, 1.0f);
        addTone(buffer, rate, 0.25f, 0.28f, 311.0f, 311.0f, 0.30f, Waveform::Saw, 1.0f);
        addTone(buffer, rate, 0.50f, 0.34f, 196.0f, 196.0f, 0.32f, Waveform::Saw, 0.9f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::GameOver)] = std::move(buffer);
    }

    // Pickup: bright rising two-note chime.
    {
        std::vector<float> buffer = bufferFor(0.26f);
        addTone(buffer, rate, 0.00f, 0.12f, 880.0f, 1046.0f, 0.30f, Waveform::Triangle, 1.6f);
        addTone(buffer, rate, 0.09f, 0.16f, 1318.0f, 1568.0f, 0.32f, Waveform::Triangle, 1.4f);
        addTone(buffer, rate, 0.09f, 0.14f, 2637.0f, 3136.0f, 0.10f, Waveform::Sine, 2.2f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::Pickup)] = std::move(buffer);
    }

    // Overheat: short descending buzz with a little noise grit.
    {
        NoiseSource noise;
        std::vector<float> buffer = bufferFor(0.34f);
        addTone(buffer, rate, 0.00f, 0.32f, 300.0f, 96.0f, 0.34f, Waveform::Square, 2.0f);
        addTone(buffer, rate, 0.00f, 0.26f, 150.0f, 60.0f, 0.22f, Waveform::Saw, 2.4f);
        addNoise(buffer, rate, 0.00f, 0.20f, 0.18f, 4.0f, noise);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::Overheat)] = std::move(buffer);
    }

    // Courier enter: two-step rising transmission chime (pink courier incoming).
    {
        std::vector<float> buffer = bufferFor(0.46f);
        addTone(buffer, rate, 0.00f, 0.16f, 587.0f, 784.0f, 0.26f, Waveform::Triangle, 1.8f);
        addTone(buffer, rate, 0.14f, 0.26f, 880.0f, 1175.0f, 0.28f, Waveform::Triangle, 1.5f);
        addTone(buffer, rate, 0.14f, 0.22f, 1760.0f, 2349.0f, 0.10f, Waveform::Sine, 2.0f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::CourierEnter)] = std::move(buffer);
    }

    // Courier shot: compact focused bolt, brighter and shorter than enemy eggs.
    {
        std::vector<float> buffer = bufferFor(0.13f);
        addTone(buffer, rate, 0.00f, 0.12f, 620.0f, 310.0f, 0.26f, Waveform::Saw, 2.4f);
        addTone(buffer, rate, 0.00f, 0.09f, 310.0f, 180.0f, 0.12f, Waveform::Square, 2.6f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::CourierShot)] = std::move(buffer);
    }

    // Courier warning: two urgent high beeps for the final escape window.
    {
        std::vector<float> buffer = bufferFor(0.38f);
        addTone(buffer, rate, 0.00f, 0.11f, 784.0f, 784.0f, 0.26f, Waveform::Square, 1.6f);
        addTone(buffer, rate, 0.17f, 0.13f, 988.0f, 988.0f, 0.28f, Waveform::Square, 1.4f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::CourierWarning)] = std::move(buffer);
    }

    // Courier destroyed: heavier hull breakup with a bright cargo pop on top.
    {
        NoiseSource noise;
        std::vector<float> buffer = bufferFor(0.58f);
        addNoise(buffer, rate, 0.00f, 0.56f, 0.44f, 2.2f, noise);
        addTone(buffer, rate, 0.00f, 0.42f, 300.0f, 52.0f, 0.34f, Waveform::Saw, 1.9f);
        addTone(buffer, rate, 0.10f, 0.26f, 990.0f, 1480.0f, 0.18f, Waveform::Triangle, 1.8f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::CourierDestroyed)] = std::move(buffer);
    }

    // Courier escape: descending whoosh as the courier climbs out of the field.
    {
        NoiseSource noise;
        std::vector<float> buffer = bufferFor(0.46f);
        addTone(buffer, rate, 0.00f, 0.44f, 660.0f, 196.0f, 0.26f, Waveform::Triangle, 1.5f);
        addTone(buffer, rate, 0.00f, 0.30f, 330.0f, 110.0f, 0.16f, Waveform::Sine, 1.8f);
        addNoise(buffer, rate, 0.00f, 0.42f, 0.18f, 2.6f, noise);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::CourierEscape)] = std::move(buffer);
    }

    // Sentinel: low servo engagement, deflected-metal tick, rising sensor
    // charge, compact discharge, pneumatic vent and heavy separation.
    {
        NoiseSource noise;
        std::vector<float> buffer = bufferFor(0.32f);
        addTone(buffer, rate, 0.00f, 0.30f, 180.0f, 92.0f, 0.30f, Waveform::Saw, 1.7f);
        addTone(buffer, rate, 0.03f, 0.18f, 360.0f, 210.0f, 0.10f, Waveform::Square, 2.0f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::SentinelEnter)] = std::move(buffer);
    }
    {
        NoiseSource noise;
        std::vector<float> buffer = bufferFor(0.10f);
        addTone(buffer, rate, 0.00f, 0.08f, 1250.0f, 720.0f, 0.26f, Waveform::Triangle, 3.0f);
        addNoise(buffer, rate, 0.00f, 0.06f, 0.24f, 4.0f, noise);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::SentinelArmorHit)] = std::move(buffer);
    }
    {
        NoiseSource noise;
        std::vector<float> buffer = bufferFor(0.42f);
        addTone(buffer, rate, 0.00f, 0.40f, 240.0f, 780.0f, 0.22f, Waveform::Triangle, 1.6f);
        addTone(buffer, rate, 0.08f, 0.30f, 480.0f, 1180.0f, 0.10f, Waveform::Sine, 2.2f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::SentinelCharge)] = std::move(buffer);
    }
    {
        NoiseSource noise;
        std::vector<float> buffer = bufferFor(0.22f);
        addTone(buffer, rate, 0.00f, 0.18f, 920.0f, 260.0f, 0.34f, Waveform::Saw, 2.8f);
        addNoise(buffer, rate, 0.00f, 0.16f, 0.26f, 3.2f, noise);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::SentinelBurst)] = std::move(buffer);
    }
    {
        NoiseSource noise;
        std::vector<float> buffer = bufferFor(0.34f);
        addNoise(buffer, rate, 0.00f, 0.30f, 0.22f, 1.8f, noise);
        addTone(buffer, rate, 0.02f, 0.20f, 420.0f, 180.0f, 0.12f, Waveform::Triangle, 2.0f);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::SentinelVent)] = std::move(buffer);
    }
    {
        NoiseSource noise;
        std::vector<float> buffer = bufferFor(0.52f);
        addTone(buffer, rate, 0.00f, 0.46f, 320.0f, 94.0f, 0.34f, Waveform::Saw, 1.5f);
        addNoise(buffer, rate, 0.00f, 0.44f, 0.32f, 2.4f, noise);
        clampBuffer(buffer);
        buffers_[static_cast<std::size_t>(SoundEffect::SentinelDestroyed)] = std::move(buffer);
    }
}

const std::vector<float>& SoundBank::samples(SoundEffect effect) const noexcept {
    static const std::vector<float> kEmpty;
    const int index = static_cast<int>(effect);
    if (index < 0 || index >= static_cast<int>(buffers_.size())) {
        return kEmpty;
    }
    return buffers_[static_cast<std::size_t>(index)];
}

// --- AudioMixer --------------------------------------------------------------

void AudioMixer::initialize(int sampleRate, int maxVoices) {
    std::lock_guard<std::mutex> lock(mutex_);
    sampleRate_ = sampleRate > 0 ? sampleRate : 44100;
    maxVoices_ = std::max(1, maxVoices);
    bank_.generate(sampleRate_);
    voices_.clear();
    voices_.reserve(static_cast<std::size_t>(maxVoices_));
    initialized_ = true;
}

void AudioMixer::shutdown() noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    voices_.clear();
    initialized_ = false;
}

bool AudioMixer::isInitialized() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return initialized_;
}

int AudioMixer::sampleRate() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return sampleRate_;
}

void AudioMixer::play(SoundEffect effect, float gain) noexcept {
    if (static_cast<int>(effect) < 0 || static_cast<int>(effect) >= kSoundEffectCount) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_ || gain <= 0.0f) {
        return;
    }
    if (bank_.samples(effect).empty()) {
        return;
    }
    if (static_cast<int>(voices_.size()) >= maxVoices_) {
        // Recycle the oldest voice so new sounds are never dropped outright.
        voices_.erase(voices_.begin());
    }
    Voice voice;
    voice.effect = effect;
    voice.cursor = 0;
    voice.gain = std::min(gain, 2.0f);
    voices_.push_back(voice);
}

void AudioMixer::mix(std::int16_t* stereoOut, int frames) noexcept {
    if (stereoOut == nullptr || frames <= 0) {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (!initialized_) {
        std::fill(stereoOut, stereoOut + static_cast<std::size_t>(frames) * 2u,
                  static_cast<std::int16_t>(0));
        return;
    }

    const float master = masterVolume_;
    for (int frame = 0; frame < frames; ++frame) {
        float sum = 0.0f;
        for (Voice& voice : voices_) {
            const std::vector<float>& buffer = bank_.samples(voice.effect);
            if (voice.cursor < buffer.size()) {
                sum += buffer[voice.cursor] * voice.gain;
                ++voice.cursor;
            }
        }
        const float scaled = std::clamp(sum * master, -1.0f, 1.0f);
        const std::int16_t sample =
            static_cast<std::int16_t>(scaled * 32767.0f);
        stereoOut[static_cast<std::size_t>(frame) * 2u] = sample;
        stereoOut[static_cast<std::size_t>(frame) * 2u + 1u] = sample;
    }

    // Retire voices that reached the end of their buffers.
    voices_.erase(
        std::remove_if(voices_.begin(), voices_.end(),
                       [this](const Voice& voice) {
                           return voice.cursor >= bank_.samples(voice.effect).size();
                       }),
        voices_.end());
}

void AudioMixer::setMasterVolume(float volume) noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    masterVolume_ = std::clamp(volume, 0.0f, 1.0f);
}

float AudioMixer::masterVolume() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return masterVolume_;
}

int AudioMixer::activeVoices() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int>(voices_.size());
}

int AudioMixer::maxVoices() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return maxVoices_;
}

void AudioMixer::stopAll() noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    voices_.clear();
}

}  // namespace cw::audio
