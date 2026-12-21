#include "platform/Window.h"

#include <SDL3/SDL.h>

#include <cstdint>

namespace cw::platform {

Window::~Window() {
    destroy();
}

bool Window::create(const WindowDesc& desc, std::string* errorOut) {
    destroy();

    SDL_WindowFlags flags = 0;
    if (desc.fullscreen) {
        flags |= SDL_WINDOW_FULLSCREEN;
    }
    if (desc.resizable) {
        flags |= SDL_WINDOW_RESIZABLE;
    }
    if (desc.highDpi) {
        flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
    }

    // SDL3 CreateWindow signature: (title, w, h, flags). The requested size is
    // clamped to a sane minimum so a bad config cannot create a 0-pixel window.
    const int requestedWidth = desc.width > 0 ? desc.width : 1920;
    const int requestedHeight = desc.height > 0 ? desc.height : 1080;
    SDL_Window* window = SDL_CreateWindow(desc.title.c_str(), requestedWidth, requestedHeight, flags);
    if (window == nullptr) {
        if (errorOut != nullptr) {
            *errorOut = SDL_GetError();
        }
        return false;
    }

    window_ = window;
    width_ = requestedWidth;
    height_ = requestedHeight;
    refreshPixelSize();
    return true;
}

void Window::destroy() noexcept {
    if (window_ != nullptr) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    width_ = height_ = pixelWidth_ = pixelHeight_ = 0;
}

void Window::refreshPixelSize() noexcept {
    if (window_ == nullptr) {
        return;
    }
    int w = 0;
    int h = 0;
    SDL_GetWindowSize(window_, &w, &h);
    width_ = w;
    height_ = h;

    int pw = 0;
    int ph = 0;
    if (!SDL_GetWindowSizeInPixels(window_, &pw, &ph)) {
        pw = w;
        ph = h;
    }
    pixelWidth_ = pw > 0 ? pw : 1;
    pixelHeight_ = ph > 0 ? ph : 1;
}

void* Window::nativeHandle() const noexcept {
    if (window_ == nullptr) {
        return nullptr;
    }
    SDL_PropertiesID props = SDL_GetWindowProperties(window_);
#if defined(SDL_PLATFORM_WIN32)
    // Verified SDL3 native-window property path. Returns HWND as void* on Win32.
    return SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
#elif defined(SDL_PLATFORM_MACOS)
    return SDL_GetPointerProperty(props, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
#elif defined(SDL_PLATFORM_LINUX)
    const Sint64 x11 = SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
    if (x11 != 0) {
        return reinterpret_cast<void*>(static_cast<std::uintptr_t>(x11));
    }
    return SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr);
#else
    return nullptr;
#endif
}

}  // namespace cw::platform
