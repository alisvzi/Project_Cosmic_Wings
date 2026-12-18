#include "app/Application.h"

#include "core/Log.h"
#include "core/Time.h"

#include <SDL3/SDL.h>

#include <cstdio>
#include <cstring>
#include <string>

namespace cw::app {
namespace {

constexpr const char* kLogCategory = "app";
constexpr const char* kPlatformCategory = "platform";
constexpr const char* kRendererCategory = "renderer";

core::LogLevel parseLogLevel(const std::string& text) {
    if (text == "trace") return core::LogLevel::Trace;
    if (text == "warn") return core::LogLevel::Warn;
    if (text == "error") return core::LogLevel::Error;
    return core::LogLevel::Info;
}

}  // namespace

Application::~Application() {
    shutdown();
}

int Application::run(int argc, char** argv) {
    std::string configPath;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--config") == 0 && i + 1 < argc) {
            configPath = argv[++i];
        }
    }

    config_ = core::Config::defaults();
    if (!configPath.empty()) {
        std::string error;
        if (config_.load(configPath, &error)) {
            core::Log::info(kLogCategory, "loaded config: " + configPath);
        } else {
            core::Log::warn(kLogCategory,
                            "config not loaded (" + configPath + "): " + error);
        }
    }

    core::Log::setLevel(parseLogLevel(config_.getString("log.level", "info")));

    if (!initialize()) {
        shutdown();
        return 1;
    }

    core::Log::info(kLogCategory, "Project Cosmic Wings starting");
    core::Log::info(kLogCategory, "locale=" + config_.getString("locale", "en"));

    core::WallClock clock;
    core::FixedTimestep timestep(1.0 / 60.0);

    running_ = true;
    while (running_) {
        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            processEvent(event);
        }

        const double delta = clock.tickSeconds();
        (void)timestep.advance(delta);

        renderer_.renderFrame();
    }

    core::Log::info(kLogCategory,
                    "shutting down after " + std::to_string(renderer_.frameCount()) +
                        " frames");
    shutdown();
    return 0;
}

bool Application::initialize() {
    // SDL3: SDL_Init returns bool, true on success.
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        core::Log::error(kPlatformCategory, std::string("SDL_Init failed: ") + SDL_GetError());
        return false;
    }
    sdlInitialized_ = true;

    platform::WindowDesc desc;
    desc.title = config_.getString("window.title", "Project Cosmic Wings");
    desc.width = config_.getInt("window.width", 1280);
    desc.height = config_.getInt("window.height", 720);
    desc.resizable = config_.getBool("window.resizable", true);
    desc.highDpi = config_.getBool("window.highDpi", true);

    std::string error;
    if (!window_.create(desc, &error)) {
        core::Log::error(kPlatformCategory, "SDL_CreateWindow failed: " + error);
        return false;
    }

    core::Log::info(kPlatformCategory,
                    "window created " + std::to_string(window_.width()) + "x" +
                        std::to_string(window_.height()) + " (pixels " +
                        std::to_string(window_.pixelWidth()) + "x" +
                        std::to_string(window_.pixelHeight()) + ")");

    renderer::RendererDesc rdesc;
    rdesc.nativeWindowHandle = window_.nativeHandle();
    rdesc.pixelWidth = window_.pixelWidth();
    rdesc.pixelHeight = window_.pixelHeight();
    rdesc.vsync = config_.getBool("renderer.vsync", true);

    if (!renderer_.initialize(rdesc, &error)) {
        core::Log::error(kRendererCategory, "renderer init failed: " + error);
        return false;
    }

    pumpDevices();
    return true;
}

void Application::shutdown() noexcept {
    renderer_.shutdown();
    window_.destroy();
    if (sdlInitialized_) {
        SDL_Quit();
        sdlInitialized_ = false;
    }
}

void Application::pumpDevices() {
    int keyboardCount = 0;
    SDL_JoystickID* keyboards = SDL_GetKeyboards(&keyboardCount);
    if (keyboards != nullptr) {
        SDL_free(keyboards);
    }
    core::Log::info(kPlatformCategory,
                    "keyboards detected: " + std::to_string(keyboardCount));

    int gamepadCount = 0;
    SDL_JoystickID* gamepads = SDL_GetGamepads(&gamepadCount);
    if (gamepads != nullptr) {
        SDL_free(gamepads);
    }
    core::Log::info(kPlatformCategory,
                    "gamepads detected: " + std::to_string(gamepadCount));
}

void Application::processEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            running_ = false;
            break;

        case SDL_EVENT_KEY_DOWN:
            if (event.key.key == SDLK_ESCAPE) {
                running_ = false;
            }
            break;

        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_RESIZED: {
            window_.refreshPixelSize();
            if (renderer_.isInitialized()) {
                renderer_.resize(window_.pixelWidth(), window_.pixelHeight());
            }
            core::Log::info(kPlatformCategory,
                            "resized to " + std::to_string(window_.pixelWidth()) + "x" +
                                std::to_string(window_.pixelHeight()) + " px");
            break;
        }

        case SDL_EVENT_GAMEPAD_ADDED: {
            const char* rawName = SDL_GetGamepadNameForID(event.gdevice.which);
            const std::string name = rawName != nullptr ? rawName : "unknown";
            core::Log::info(kPlatformCategory, "gamepad added: " + name);
            break;
        }

        case SDL_EVENT_GAMEPAD_REMOVED:
            core::Log::info(kPlatformCategory, "gamepad removed");
            break;

        default:
            break;
    }
}

}  // namespace cw::app
