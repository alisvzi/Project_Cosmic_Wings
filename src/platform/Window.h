#pragma once

#include <cstdint>
#include <string>

struct SDL_Window;

namespace cw::platform {

struct WindowDesc {
    std::string title = "Project Cosmic Wings";
    int width = 1920;
    int height = 1080;
    bool resizable = true;
    bool highDpi = true;
    bool fullscreen = false;  // desktop fullscreen (borderless) at creation
};

/// Owning RAII wrapper over an SDL3 window. Exposes its native handle so the
/// renderer can create a bgfx swapchain without platform code touching SDL.
class Window final {
public:
    Window() = default;
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) = delete;
    Window& operator=(Window&&) = delete;

    bool create(const WindowDesc& desc, std::string* errorOut = nullptr);
    void destroy() noexcept;

    bool isValid() const noexcept { return window_ != nullptr; }

    /// Logical size in window coordinates.
    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }

    /// Framebuffer size in pixels (differs from logical size on hi-DPI).
    int pixelWidth() const noexcept { return pixelWidth_; }
    int pixelHeight() const noexcept { return pixelHeight_; }

    /// Re-queries pixel dimensions after a resize event.
    void refreshPixelSize() noexcept;

    /// Native window handle for the renderer boundary (HWND on Win32).
    void* nativeHandle() const noexcept;

    SDL_Window* sdlWindow() const noexcept { return window_; }

private:
    SDL_Window* window_ = nullptr;
    int width_ = 0;
    int height_ = 0;
    int pixelWidth_ = 0;
    int pixelHeight_ = 0;
};

}  // namespace cw::platform
