#pragma once

#include "core/Config.h"
#include "platform/Window.h"
#include "renderer/Renderer.h"

#include <SDL3/SDL_events.h>

namespace cw::app {

/// Composition root: owns SDL lifecycle, window, renderer and the main loop.
class Application final {
public:
    Application() = default;
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    /// Parses optional command line options such as --config <path>.
    int run(int argc, char** argv);

private:
    bool initialize();
    void shutdown() noexcept;
    void processEvent(const SDL_Event& event);
    void pumpDevices();

    core::Config config_;
    platform::Window window_;
    renderer::Renderer renderer_;
    bool sdlInitialized_ = false;
    bool running_ = false;
};

}  // namespace cw::app
