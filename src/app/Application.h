#pragma once

#include "app/DemoScene.h"
#include "app/GameScene.h"
#include "core/Config.h"
#include "gameplay/GameplayConfig.h"
#include "input/InputRouter.h"
#include "platform/Window.h"
#include "renderer/Camera2D.h"
#include "renderer/Renderer.h"
#include "renderer/ShaderLibrary.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>

#include <vector>

namespace cw::app {

/// Composition root: owns SDL lifecycle, window, renderer, input routing and
/// the main loop. Runs the playable co-op scene by default and the Phase 2
/// showcase scene with --demo.
class Application final {
public:
    Application() = default;
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    /// Parses optional command line options:
    ///   --config <path>   configuration file
    ///   --players <1|2>   active player ships (default 2)
    ///   --demo            run the Phase 2 showcase scene instead of gameplay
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

    core::Config config_;
    gameplay::GameplayConfig gameConfig_{};
    platform::Window window_;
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
