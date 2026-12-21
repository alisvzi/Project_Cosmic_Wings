#include "platform/SdlAudio.h"

#include <SDL3/SDL_init.h>

#include <algorithm>

namespace cw::platform {
namespace {

constexpr int kSampleRate = 44100;
constexpr int kChannels = 2;
constexpr int kChunkFrames = 1024;

}  // namespace

SdlAudio::~SdlAudio() {
    shutdown();
}

bool SdlAudio::initialize(float masterVolume, std::string* errorOut) {
    if (stream_ != nullptr) {
        return true;
    }
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        if (errorOut != nullptr) {
            *errorOut = std::string("SDL_InitSubSystem(SDL_INIT_AUDIO) failed: ") + SDL_GetError();
        }
        return false;
    }
    subsystemInitialized_ = true;

    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_S16;
    spec.channels = kChannels;
    spec.freq = kSampleRate;

    mixer_.initialize(spec.freq, 16);
    mixer_.setMasterVolume(std::clamp(masterVolume, 0.0f, 1.0f));
    scratch_.assign(static_cast<std::size_t>(kChunkFrames * kChannels), 0);

    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec,
                                        &SdlAudio::streamCallback, this);
    if (stream_ == nullptr) {
        if (errorOut != nullptr) {
            *errorOut = std::string("SDL_OpenAudioDeviceStream failed: ") + SDL_GetError();
        }
        mixer_.shutdown();
        scratch_.clear();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        subsystemInitialized_ = false;
        return false;
    }

    SDL_ResumeAudioStreamDevice(stream_);
    return true;
}

void SdlAudio::shutdown() noexcept {
    if (stream_ != nullptr) {
        // Destroying the stream also closes the bound audio device.
        SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
    }
    mixer_.shutdown();
    scratch_.clear();
    if (subsystemInitialized_) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        subsystemInitialized_ = false;
    }
}

void SDLCALL SdlAudio::streamCallback(void* userdata, SDL_AudioStream* stream,
                                      int additionalAmount, int totalAmount) {
    (void)totalAmount;
    auto* self = static_cast<SdlAudio*>(userdata);
    if (self == nullptr || stream == nullptr || additionalAmount <= 0) {
        return;
    }
    const int bytesPerFrame = static_cast<int>(sizeof(std::int16_t)) * kChannels;
    int remainingFrames = additionalAmount / bytesPerFrame;
    while (remainingFrames > 0) {
        const int chunk = std::min(remainingFrames, kChunkFrames);
        self->mixer_.mix(self->scratch_.data(), chunk);
        SDL_PutAudioStreamData(stream, self->scratch_.data(), chunk * bytesPerFrame);
        remainingFrames -= chunk;
    }
}

}  // namespace cw::platform
