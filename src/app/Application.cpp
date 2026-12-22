#include "app/Application.h"

#include "app/AssetPaths.h"
#include "core/Log.h"
#include "core/Time.h"
#include "platform/InputTranslation.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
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
        } else if (std::strcmp(argv[i], "--demo") == 0) {
            demoMode_ = true;
        } else if (std::strcmp(argv[i], "--players") == 0 && i + 1 < argc) {
            const int requested = std::atoi(argv[++i]);
            playerCount_ = std::clamp(requested, 1, input::InputRouter::kMaxPlayers);
        } else if (std::strcmp(argv[i], "--locale") == 0 && i + 1 < argc) {
            requestedLocale_ = argv[++i];
        } else if (std::strcmp(argv[i], "--width") == 0 && i + 1 < argc) {
            cliWidth_ = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--height") == 0 && i + 1 < argc) {
            cliHeight_ = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--fullscreen") == 0) {
            cliFullscreen_ = true;
        } else if (std::strcmp(argv[i], "--autofire") == 0) {
            cliAutoFire_ = true;
        } else if (std::strcmp(argv[i], "--start-wave") == 0 && i + 1 < argc) {
            cliStartWave_ = std::clamp(std::atoi(argv[++i]), 1, 100000);
        } else if (std::strcmp(argv[i], "--scale") == 0 && i + 1 < argc) {
            cliScale_ = static_cast<float>(std::atof(argv[++i]));
        } else if (std::strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
            screenshotPath_ = argv[++i];
        } else if (std::strcmp(argv[i], "--screenshot-frame") == 0 && i + 1 < argc) {
            screenshotFrame_ = std::clamp(std::atoi(argv[++i]), 1, 1000000);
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
    if (!demoMode_ && playerCount_ == 2) {
        playerCount_ = std::clamp(config_.getInt("game.players", playerCount_), 1,
                                  input::InputRouter::kMaxPlayers);
    }

    loadLocalization();

    if (!initialize()) {
        shutdown();
        return 1;
    }

    core::Log::info(kLogCategory, "Project Cosmic Wings starting");
    core::Log::info(kLogCategory, "locale=" + std::string(localization_.localeCode()) + " (" +
                                      std::string(localization::directionName(
                                          localization_.direction())) +
                                      ")");

    core::WallClock clock;
    core::FixedTimestep timestep(1.0 / 60.0);
    double timeSeconds = 0.0;

    running_ = true;
    while (running_) {
        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            processEvent(event);
        }

        const double delta = clock.tickSeconds();
        (void)timestep.advance(delta);
        const float frameDelta = static_cast<float>(delta);
        timeSeconds += delta;

        // Resolve raw keyboard/gamepad state into per-player intent once per
        // frame; both slots are sampled independently by InputRouter.
        input_.update();

        if (gameSceneActive_) {
            // Visual-check aid: --autofire holds Fire on every slot so
            // screenshot runs exercise bolts, hit flashes and explosions.
            std::array<input::PlayerInput, input::InputRouter::kMaxPlayers> frameInputs =
                input_.inputs();
            if (cliAutoFire_) {
                for (input::PlayerInput& slot : frameInputs) {
                    slot.fire = true;
                }
            }
            gameScene_.update(frameDelta, frameInputs, static_cast<float>(timeSeconds));
            renderer_.beginFrame(camera_);
            gameScene_.render(shaders_.handles(), camera_, static_cast<float>(timeSeconds));
            renderer_.endFrame();
        } else if (sceneActive_) {
            scene_.update(frameDelta, static_cast<float>(timeSeconds));
            renderer_.beginFrame(camera_);
            scene_.render(shaders_.handles(), camera_, static_cast<float>(timeSeconds));
            renderer_.endFrame();
        } else {
            renderer_.renderFrame();
        }

        ++frameCounter_;
        if (!screenshotPath_.empty()) {
            if (!screenshotRequested_ && frameCounter_ >= screenshotFrame_) {
                renderer_.requestScreenshot(screenshotPath_);
                screenshotRequested_ = true;
                core::Log::info(kLogCategory,
                                "screenshot requested: " + screenshotPath_ + ".tga");
            } else if (screenshotRequested_ && frameCounter_ >= screenshotFrame_ + 10) {
                running_ = false;
            }
        }
    }

    core::Log::info(kLogCategory,
                    "shutting down after " + std::to_string(renderer_.frameCount()) +
                        " frames");
    shutdown();
    return 0;
}

bool Application::loadGameplayConfig() {
    static const char* kCandidates[] = {
        "assets/data/gameplay.json",
        "../assets/data/gameplay.json",
        "../../assets/data/gameplay.json",
    };
    for (const char* candidate : kCandidates) {
        if (!std::filesystem::exists(candidate)) {
            continue;
        }
        std::string error;
        if (gameplay::GameplayConfig::loadFromFile(candidate, &gameConfig_, &error)) {
            core::Log::info(kLogCategory, std::string("loaded gameplay data: ") + candidate);
            return true;
        }
        core::Log::warn(kLogCategory,
                        std::string("gameplay data rejected (") + candidate + "): " + error);
    }
    gameConfig_ = gameplay::GameplayConfig::defaults();
    core::Log::info(kLogCategory, "using built-in gameplay defaults");
    return false;
}

void Application::loadLocalization() {
    const std::filesystem::path directory = findAssetDirectory("assets/localization");
    if (directory.empty()) {
        core::Log::warn(kLogCategory,
                        "localization directory not found; raw keys will be shown");
    } else {
        localization::LocalizationDiagnostics diagnostics;
        if (localization_.loadFromDirectory(directory, &diagnostics)) {
            for (const std::string& warning : diagnostics.warnings) {
                core::Log::warn(kLogCategory, warning);
            }
            for (const std::string& error : diagnostics.errors) {
                core::Log::error(kLogCategory, error);
            }
            std::string summary = "localization loaded from " + directory.string() + " (";
            const auto& locales = localization_.availableLocales();
            for (std::size_t i = 0; i < locales.size(); ++i) {
                if (i > 0) {
                    summary += ", ";
                }
                summary += localization::localeCode(locales[i]);
            }
            summary += ")";
            core::Log::info(kLogCategory, summary);
            for (const std::string& issue : localization_.validate()) {
                core::Log::warn(kLogCategory, "catalog validation: " + issue);
            }
        } else {
            for (const std::string& error : diagnostics.errors) {
                core::Log::error(kLogCategory, error);
            }
        }
    }

    const std::string requested =
        requestedLocale_.empty() ? config_.getString("locale", "en") : requestedLocale_;
    if (!localization_.setLocaleFromCode(requested)) {
        core::Log::warn(kLogCategory, "unknown locale '" + requested + "'; keeping '" +
                                          std::string(localization_.localeCode()) + "'");
    }
}

void Application::toggleLocale() {
    const auto& available = localization_.availableLocales();
    if (available.size() < 2) {
        core::Log::info(kLogCategory, "locale toggle ignored: fewer than two catalogs loaded");
        return;
    }
    const localization::Locale current = localization_.locale();
    const localization::Locale next = current == localization::Locale::En
                                          ? localization::Locale::Fa
                                          : localization::Locale::En;
    if (localization_.setLocale(next)) {
        core::Log::info(kLogCategory, "locale switched to " +
                                          std::string(localization_.localeCode()) + " (" +
                                          std::string(localization::directionName(
                                              localization_.direction())) +
                                          ")");
    }
}

bool Application::initialize() {
    // SDL3: SDL_Init returns bool, true on success.
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        core::Log::error(kPlatformCategory, std::string("SDL_Init failed: ") + SDL_GetError());
        return false;
    }
    sdlInitialized_ = true;

    // Basic audio (Phase 5): non-fatal, the game runs silently when no audio
    // device is available or when audio is disabled in the config.
    if (config_.getBool("audio.enabled", true)) {
        const int volumePercent = std::clamp(config_.getInt("audio.volume", 60), 0, 100);
        std::string audioError;
        if (audio_.initialize(static_cast<float>(volumePercent) / 100.0f, &audioError)) {
            core::Log::info(kLogCategory,
                            "audio ready (volume " + std::to_string(volumePercent) + "%)");
        } else {
            core::Log::warn(kLogCategory, "audio unavailable: " + audioError);
        }
    } else {
        core::Log::info(kLogCategory, "audio disabled by config");
    }

    platform::WindowDesc desc;
    desc.title = config_.getString("window.title", "Project Cosmic Wings");
    // Resolution presets: 1280x720, 1920x1080 (default), 2560x1440, 3840x2160.
    // Command line --width/--height override the config file.
    desc.width = std::clamp(cliWidth_ > 0 ? cliWidth_ : config_.getInt("window.width", 1920),
                            320, 7680);
    desc.height = std::clamp(cliHeight_ > 0 ? cliHeight_ : config_.getInt("window.height", 1080),
                             180, 4320);
    desc.resizable = config_.getBool("window.resizable", true);
    desc.highDpi = config_.getBool("window.highDpi", true);
    desc.fullscreen = cliFullscreen_ || config_.getBool("window.fullscreen", false);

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
    const double configScale = config_.getDouble("renderer.scale", 1.0);
    rdesc.renderScale = cliScale_ > 0.0f ? cliScale_ : static_cast<float>(configScale);

    if (!renderer_.initialize(rdesc, &error)) {
        core::Log::error(kRendererCategory, "renderer init failed: " + error);
        return false;
    }

    {
        char scaleText[32];
        std::snprintf(scaleText, sizeof(scaleText), "%.2f", renderer_.renderScale());
        core::Log::info(kRendererCategory,
                        std::string("render scale ") + scaleText + " (scene target " +
                            std::to_string(renderer_.renderWidth()) + "x" +
                            std::to_string(renderer_.renderHeight()) + ")");
    }

    // The camera maps the world onto the internal scene target (which equals
    // the backbuffer at render scale 1.0 and is resampled by the post pass).
    camera_.setViewport(renderer_.renderWidth(), renderer_.renderHeight());

    std::string shaderError;
    if (shaders_.initialize(&shaderError)) {
        // Presentation pass: offscreen scene target -> bloom -> composite.
        renderer::PostSettings post{};
        post.bloomStrength = std::clamp(
            static_cast<float>(config_.getDouble("renderer.post.bloom", post.bloomStrength)),
            0.0f, 4.0f);
        post.bloomThreshold = std::clamp(
            static_cast<float>(config_.getDouble("renderer.post.threshold", post.bloomThreshold)),
            0.0f, 2.0f);
        post.bloomKnee = std::clamp(
            static_cast<float>(config_.getDouble("renderer.post.knee", post.bloomKnee)), 0.001f,
            1.0f);
        post.exposure = std::clamp(
            static_cast<float>(config_.getDouble("renderer.post.exposure", post.exposure)), 0.1f,
            4.0f);
        post.vignette = std::clamp(
            static_cast<float>(config_.getDouble("renderer.post.vignette", post.vignette)), 0.0f,
            1.0f);
        post.grain = std::clamp(
            static_cast<float>(config_.getDouble("renderer.post.grain", post.grain)), 0.0f, 0.25f);
        post.chromaticAberration = std::clamp(
            static_cast<float>(config_.getDouble("renderer.post.chromaticAberration",
                                                 post.chromaticAberration)),
            0.0f, 8.0f);
        post.scanlines = std::clamp(
            static_cast<float>(config_.getDouble("renderer.post.scanlines", post.scanlines)), 0.0f,
            0.5f);
        post.saturation = std::clamp(
            static_cast<float>(config_.getDouble("renderer.post.saturation", post.saturation)),
            0.0f, 2.0f);
        post.vibrance = std::clamp(
            static_cast<float>(config_.getDouble("renderer.post.vibrance", post.vibrance)), 0.0f,
            1.0f);
        post.contrast = std::clamp(
            static_cast<float>(config_.getDouble("renderer.post.contrast", post.contrast)), 0.0f,
            1.0f);
        post.sharpen = std::clamp(
            static_cast<float>(config_.getDouble("renderer.post.sharpen", post.sharpen)), 0.0f,
            1.5f);
        post.fxaa = config_.getBool("renderer.post.fxaa", post.fxaa);
        renderer_.setPostSettings(post);
        renderer_.setPostShaders(shaders_.handles());

        std::string sceneError;
        if (demoMode_) {
            if (scene_.initialize(shaders_.handles(), &localization_, &sceneError)) {
                sceneActive_ = true;
            } else {
                core::Log::error(kLogCategory, "demo scene init failed: " + sceneError);
            }
        } else {
            loadGameplayConfig();
            if (gameScene_.initialize(shaders_.handles(), gameConfig_, playerCount_,
                                      &localization_, &audio_.mixer(), &sceneError,
                                      cliStartWave_)) {
                gameSceneActive_ = true;
            } else {
                core::Log::error(kLogCategory, "game scene init failed: " + sceneError);
            }
        }
    } else {
        core::Log::warn(kLogCategory,
                        "shader library unavailable, falling back to clear screen: " +
                            shaderError);
    }

    pumpDevices();
    return true;
}

void Application::shutdown() noexcept {
    gameScene_.shutdown();
    gameSceneActive_ = false;
    audio_.shutdown();
    scene_.shutdown();
    sceneActive_ = false;
    for (OpenGamepad& gamepad : gamepads_) {
        if (gamepad.handle != nullptr) {
            SDL_CloseGamepad(gamepad.handle);
        }
    }
    gamepads_.clear();
    shaders_.shutdown();
    renderer_.shutdown();
    window_.destroy();
    if (sdlInitialized_) {
        SDL_Quit();
        sdlInitialized_ = false;
    }
}

void Application::assignFreeGamepadSlot(int deviceId) {
    for (int slot = 0; slot < playerCount_; ++slot) {
        if (input_.gamepadFor(slot) < 0) {
            input_.assignGamepad(slot, deviceId);
            core::Log::info(kPlatformCategory,
                            "gamepad " + std::to_string(deviceId) + " assigned to player " +
                                std::to_string(slot + 1));
            return;
        }
    }
    core::Log::info(kPlatformCategory,
                    "gamepad " + std::to_string(deviceId) + " connected (no free player slot)");
}

void Application::openGamepad(SDL_JoystickID id) {
    const int deviceId = static_cast<int>(id);
    for (const OpenGamepad& existing : gamepads_) {
        if (existing.id == id) {
            return;
        }
    }
    SDL_Gamepad* handle = SDL_OpenGamepad(id);
    if (handle == nullptr) {
        core::Log::warn(kPlatformCategory, std::string("SDL_OpenGamepad failed: ") + SDL_GetError());
        return;
    }
    gamepads_.push_back(OpenGamepad{id, handle});
    input_.setGamepadConnected(deviceId, true);

    const char* rawName = SDL_GetGamepadNameForID(id);
    const std::string name = rawName != nullptr ? rawName : "unknown";
    core::Log::info(kPlatformCategory, "gamepad opened: " + name);
    assignFreeGamepadSlot(deviceId);
}

void Application::closeGamepad(SDL_JoystickID id) {
    for (std::size_t i = 0; i < gamepads_.size(); ++i) {
        if (gamepads_[i].id != id) {
            continue;
        }
        if (gamepads_[i].handle != nullptr) {
            SDL_CloseGamepad(gamepads_[i].handle);
        }
        gamepads_.erase(gamepads_.begin() + static_cast<std::ptrdiff_t>(i));
        break;
    }
    input_.setGamepadConnected(static_cast<int>(id), false);
    core::Log::info(kPlatformCategory, "gamepad removed");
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
    core::Log::info(kPlatformCategory,
                    "gamepads detected: " + std::to_string(gamepadCount));
    if (gamepads != nullptr) {
        for (int i = 0; i < gamepadCount; ++i) {
            openGamepad(gamepads[i]);
        }
        SDL_free(gamepads);
    }
}

void Application::processEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            running_ = false;
            break;

        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP: {
            const bool down = event.type == SDL_EVENT_KEY_DOWN;
            if (down && event.key.scancode == SDL_SCANCODE_ESCAPE) {
                running_ = false;
                break;
            }
            if (down && event.key.scancode == SDL_SCANCODE_L) {
                toggleLocale();
                break;
            }
            input::Key key = input::Key::Unknown;
            if (platform::translateKey(event.key.scancode, &key)) {
                input_.setKey(key, down);
            }
            break;
        }

        case SDL_EVENT_GAMEPAD_ADDED:
            openGamepad(event.gdevice.which);
            break;

        case SDL_EVENT_GAMEPAD_REMOVED:
            closeGamepad(event.gdevice.which);
            break;

        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP: {
            input::GamepadButton button = input::GamepadButton::Count;
            if (platform::translateGamepadButton(event.gbutton.button, &button)) {
                input_.setGamepadButton(static_cast<int>(event.gbutton.which), button,
                                        event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN);
            }
            break;
        }

        case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
            input::GamepadAxis axis = input::GamepadAxis::Count;
            if (platform::translateGamepadAxis(event.gaxis.axis, &axis)) {
                const float value =
                    std::clamp(static_cast<float>(event.gaxis.value) / 32767.0f, -1.0f, 1.0f);
                input_.setGamepadAxis(static_cast<int>(event.gaxis.which), axis, value);
            }
            break;
        }

        case SDL_EVENT_WINDOW_FOCUS_LOST:
            // Drop held keys/buttons so ships do not keep moving while the
            // window is in the background.
            input_.clearState();
            break;

        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_RESIZED: {
            window_.refreshPixelSize();
            if (renderer_.isInitialized()) {
                renderer_.resize(window_.pixelWidth(), window_.pixelHeight());
            }
            camera_.setViewport(renderer_.renderWidth(), renderer_.renderHeight());
            core::Log::info(kPlatformCategory,
                            "resized to " + std::to_string(window_.pixelWidth()) + "x" +
                                std::to_string(window_.pixelHeight()) + " px");
            break;
        }

        default:
            break;
    }
}

}  // namespace cw::app
