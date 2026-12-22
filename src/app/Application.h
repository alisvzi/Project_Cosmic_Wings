#pragma once

#include "app/DemoScene.h"
#include "app/GameScene.h"
#include "core/Config.h"
#include "gameplay/GameplayConfig.h"
#include "input/InputRouter.h"
#include "localization/Localization.h"
#include "platform/SdlAudio.h"
#include "platform/Window.h"
#include "renderer/Camera2D.h"
#include "renderer/Renderer.h"
#include "renderer/ShaderLibrary.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>

#include <string>
#include <vector>

namespace cw::app {

/// Composition root: owns SDL lifecycle, window, renderer, input routing,
/// localization and the main loop. Runs the playable co-op scene by default
/// and the showcase scene with --demo.
class Application final {
public:
    Application() = default;
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    /// Parses optional command line options:
    ///   --config <path>      configuration file
    ///   --players <1|2>      active player ships (default 2)
    ///   --locale <en|fa>     initial language (default from config or "en")
    ///   --demo               run the showcase scene instead of gameplay
    ///   --width <px>         override window.width (e.g. 1920, 2560, 3840)
    ///   --height <px>        override window.height (e.g. 1080, 1440, 2160)
    ///   --fullscreen         start in desktop fullscreen (overrides window.fullscreen)
    ///   --scale <f>          internal render scale 0.5..2.0 (overrides renderer.scale)
    ///   --autofire           hold Fire for every slot (visual checks, combat FX screenshots)
    ///   --start-wave <n>     begin the endless loop at wave n (QA: 9 = courier, 49 = Drift Cache)
    ///   --screenshot <path>  save a back-buffer screenshot as <path>.tga and exit
    ///   --screenshot-frame <n> frame to capture (default 30; exits 10 frames later)
    int run(int argc, char** argv);

private:
    struct OpenGamepad {
        SDL_JoystickID id = 0;
        SDL_Gamepad* handle = nullptr;
    };

    bool initialize();
    void shutdown() noexcept;
    void processEvent(const SDL_Event& event);
    void pumpDevices();
    void openGamepad(SDL_JoystickID id);
    void closeGamepad(SDL_JoystickID id);
    void assignFreeGamepadSlot(int deviceId);
    bool loadGameplayConfig();
    void loadLocalization();
    void toggleLocale();

    core::Config config_;
    gameplay::GameplayConfig gameConfig_{};
    localization::Localization localization_;
    std::string requestedLocale_;
    std::string screenshotPath_;
    int frameCounter_ = 0;
    int cliWidth_ = 0;
    int cliHeight_ = 0;
    float cliScale_ = 0.0f;
    bool cliFullscreen_ = false;
    bool cliAutoFire_ = false;
    int cliStartWave_ = 1;
    int screenshotFrame_ = 30;
    bool screenshotRequested_ = false;
    platform::Window window_;
    platform::SdlAudio audio_;
    renderer::Renderer renderer_;
    renderer::ShaderLibrary shaders_;
    renderer::Camera2D camera_;
    input::InputRouter input_;
    DemoScene scene_;
    GameScene gameScene_;
    std::vector<OpenGamepad> gamepads_;
    bool sceneActive_ = false;
    bool gameSceneActive_ = false;
    bool demoMode_ = false;
    int playerCount_ = 2;
    bool sdlInitialized_ = false;
    bool running_ = false;
};

}  // namespace cw::app
