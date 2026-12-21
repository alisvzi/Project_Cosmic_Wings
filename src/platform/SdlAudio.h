#pragma once

#include "audio/Audio.h"

#include <SDL3/SDL_audio.h>

#include <cstdint>
#include <string>
#include <vector>

namespace cw::platform {

/// SDL3 audio output backend: opens the default playback device as a 44.1 kHz
/// stereo S16 stream and pulls mixed samples from an audio::AudioMixer in the
/// stream callback. Only this module and app include SDL3 audio headers.
class SdlAudio final {
public:
    SdlAudio() = default;
    ~SdlAudio();

    SdlAudio(const SdlAudio&) = delete;
    SdlAudio& operator=(const SdlAudio&) = delete;

    /// Initializes SDL audio and opens the playback stream. Failure is
    /// non-fatal: the game keeps running silently.
    bool initialize(float masterVolume = 0.6f, std::string* errorOut = nullptr);
    void shutdown() noexcept;
    bool isReady() const noexcept { return stream_ != nullptr; }

    audio::AudioMixer& mixer() noexcept { return mixer_; }
    const audio::AudioMixer& mixer() const noexcept { return mixer_; }

private:
    static void SDLCALL streamCallback(void* userdata, SDL_AudioStream* stream,
                                       int additionalAmount, int totalAmount);

    SDL_AudioStream* stream_ = nullptr;
    bool subsystemInitialized_ = false;
    audio::AudioMixer mixer_;
    std::vector<std::int16_t> scratch_;
};

}  // namespace cw::platform
