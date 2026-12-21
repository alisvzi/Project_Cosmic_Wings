#include <gtest/gtest.h>

#include "audio/Audio.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

using namespace cw::audio;

TEST(SoundBank, GeneratesAudibleDeterministicBuffersForEveryEffect) {
    SoundBank bank;
    bank.generate(44100);
    EXPECT_EQ(bank.sampleRate(), 44100);
    for (int i = 0; i < kSoundEffectCount; ++i) {
        const auto effect = static_cast<SoundEffect>(i);
        const std::vector<float>& samples = bank.samples(effect);
        EXPECT_FALSE(samples.empty()) << soundEffectName(effect);
        EXPECT_GE(samples.size(), 2000u) << soundEffectName(effect);
        float peak = 0.0f;
        for (float sample : samples) {
            EXPECT_LE(std::fabs(sample), 1.0f) << soundEffectName(effect);
            peak = std::max(peak, std::fabs(sample));
        }
        EXPECT_GT(peak, 0.05f) << soundEffectName(effect);
    }
    EXPECT_TRUE(bank.samples(SoundEffect::Count).empty());

    SoundBank other;
    other.generate(44100);
    ASSERT_EQ(bank.samples(SoundEffect::WaveClear).size(),
              other.samples(SoundEffect::WaveClear).size());
    EXPECT_FLOAT_EQ(bank.samples(SoundEffect::WaveClear)[100],
                    other.samples(SoundEffect::WaveClear)[100]);

    // Different sample rates still produce valid buffers.
    SoundBank lowRate;
    lowRate.generate(22050);
    EXPECT_LT(lowRate.samples(SoundEffect::WaveClear).size(),
              bank.samples(SoundEffect::WaveClear).size());
}

TEST(AudioMixer, PlayMixesAudioAndRetiresFinishedVoices) {
    AudioMixer mixer;
    EXPECT_FALSE(mixer.isInitialized());
    mixer.initialize(44100, 8);
    EXPECT_TRUE(mixer.isInitialized());
    EXPECT_EQ(mixer.sampleRate(), 44100);
    EXPECT_EQ(mixer.activeVoices(), 0);

    mixer.play(SoundEffect::PlayerShot, 1.0f);
    EXPECT_EQ(mixer.activeVoices(), 1);

    std::vector<std::int16_t> out(256 * 2, 0);
    mixer.mix(out.data(), 256);
    int peak = 0;
    for (std::int16_t sample : out) {
        peak = std::max(peak, std::abs(static_cast<int>(sample)));
    }
    EXPECT_GT(peak, 0);
    for (int i = 0; i < 256; ++i) {
        EXPECT_EQ(out[static_cast<std::size_t>(i) * 2], out[static_cast<std::size_t>(i) * 2 + 1]);
    }

    // PlayerShot is ~0.10 s; mixing a full second retires the voice.
    std::vector<std::int16_t> tail(44100 * 2, 0);
    mixer.mix(tail.data(), 44100);
    EXPECT_EQ(mixer.activeVoices(), 0);

    std::fill(tail.begin(), tail.end(), 0);
    mixer.mix(tail.data(), 1024);
    for (std::int16_t sample : tail) {
        EXPECT_EQ(sample, 0);
    }
}

TEST(AudioMixer, RespectsMasterVolumePolyphonyAndInvalidInputs) {
    AudioMixer mixer;
    mixer.initialize(22050, 2);
    EXPECT_EQ(mixer.maxVoices(), 2);

    mixer.setMasterVolume(0.0f);
    EXPECT_FLOAT_EQ(mixer.masterVolume(), 0.0f);
    mixer.play(SoundEffect::EnemyDestroyed, 1.0f);
    EXPECT_EQ(mixer.activeVoices(), 1);
    std::vector<std::int16_t> silent(128 * 2, 0);
    mixer.mix(silent.data(), 128);
    for (std::int16_t sample : silent) {
        EXPECT_EQ(sample, 0);
    }

    mixer.setMasterVolume(5.0f);
    EXPECT_FLOAT_EQ(mixer.masterVolume(), 1.0f);
    mixer.setMasterVolume(-2.0f);
    EXPECT_FLOAT_EQ(mixer.masterVolume(), 0.0f);
    mixer.setMasterVolume(1.0f);

    // Polyphony limit: oldest voice is recycled.
    mixer.stopAll();
    mixer.play(SoundEffect::PlayerShot, 1.0f);
    mixer.play(SoundEffect::EnemyShot, 1.0f);
    mixer.play(SoundEffect::WaveStart, 1.0f);
    EXPECT_EQ(mixer.activeVoices(), 2);

    // Zero gain, invalid effect ids and null/zero-size mixes are ignored.
    mixer.stopAll();
    mixer.play(SoundEffect::PlayerShot, 0.0f);
    EXPECT_EQ(mixer.activeVoices(), 0);
    mixer.play(static_cast<SoundEffect>(99), 1.0f);
    EXPECT_EQ(mixer.activeVoices(), 0);
    mixer.play(static_cast<SoundEffect>(-1), 1.0f);
    EXPECT_EQ(mixer.activeVoices(), 0);
    mixer.mix(nullptr, 64);
    mixer.mix(silent.data(), 0);
}

TEST(AudioMixer, ClampsOutputWhenVoicesStack) {
    AudioMixer mixer;
    mixer.initialize(44100, 8);
    mixer.setMasterVolume(1.0f);
    for (int i = 0; i < 6; ++i) {
        mixer.play(SoundEffect::EnemyDestroyed, 2.0f);
    }
    EXPECT_EQ(mixer.activeVoices(), 6);

    std::vector<std::int16_t> out(512 * 2, 0);
    mixer.mix(out.data(), 512);
    bool sawClamp = false;
    for (std::int16_t sample : out) {
        if (sample == 32767 || sample == -32767 || sample == -32768) {
            sawClamp = true;
        }
    }
    EXPECT_TRUE(sawClamp);
    EXPECT_EQ(mixer.activeVoices(), 6);  // still playing after 512 frames
}

TEST(AudioMixer, HandlesUninitializedStateSafely) {
    AudioMixer mixer;
    mixer.play(SoundEffect::PlayerShot, 1.0f);
    EXPECT_EQ(mixer.activeVoices(), 0);
    std::vector<std::int16_t> out(64 * 2, 7);
    mixer.mix(out.data(), 64);
    for (std::int16_t sample : out) {
        EXPECT_EQ(sample, 0);
    }
    mixer.shutdown();
    EXPECT_FALSE(mixer.isInitialized());

    // Re-initialization after shutdown works.
    mixer.initialize(44100, 4);
    EXPECT_TRUE(mixer.isInitialized());
    mixer.play(SoundEffect::WaveClear, 1.0f);
    EXPECT_EQ(mixer.activeVoices(), 1);
    mixer.shutdown();
    EXPECT_FALSE(mixer.isInitialized());
}
