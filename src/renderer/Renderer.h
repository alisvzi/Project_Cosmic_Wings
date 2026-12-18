#pragma once

#include <cstdint>
#include <string>

namespace cw::renderer {

struct RendererDesc {
    void* nativeWindowHandle = nullptr;
    int pixelWidth = 1280;
    int pixelHeight = 720;
    bool vsync = true;
};

/// Owns the bgfx device lifecycle. This is the only boundary allowed to call
/// bgfx directly; gameplay and UI code must never include bgfx headers.
class Renderer final {
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool initialize(const RendererDesc& desc, std::string* errorOut = nullptr);
    void shutdown() noexcept;

    bool isInitialized() const noexcept { return initialized_; }

    /// Resizes the backbuffer (pixel dimensions, hi-DPI aware).
    void resize(int pixelWidth, int pixelHeight);

    /// Clears the default view to the given RGBA color and advances a frame.
    void renderFrame(std::uint32_t rgbaColor = 0x10141fff);

    std::uint32_t frameCount() const noexcept { return frameCount_; }

private:
    std::uint32_t resetFlags() const noexcept;

    bool initialized_ = false;
    bool vsync_ = true;
    int pixelWidth_ = 0;
    int pixelHeight_ = 0;
    void* nativeWindowHandle_ = nullptr;
    std::uint32_t frameCount_ = 0;
};

}  // namespace cw::renderer
