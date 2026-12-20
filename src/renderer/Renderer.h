#pragma once

#include "renderer/Camera2D.h"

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
    /// View 0: fullscreen background (clip-space, no view transform).
    static constexpr std::uint8_t kBackgroundView = 0;
    /// View 1: 2.5D world (background → sprites/particles/meshes).
    static constexpr std::uint8_t kWorldView = 1;

    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool initialize(const RendererDesc& desc, std::string* errorOut = nullptr);
    void shutdown() noexcept;

    bool isInitialized() const noexcept { return initialized_; }

    /// Resizes the backbuffer (pixel dimensions, hi-DPI aware).
    void resize(int pixelWidth, int pixelHeight);

    /// Starts a scene frame: configures the background/world view clear,
    /// rectangles and the world view transform from the supplied camera.
    /// Submit scene content between beginFrame() and endFrame().
    void beginFrame(const Camera2D& camera, std::uint32_t clearColor = 0x000000ff);

    /// Presents the frame (bgfx::frame()).
    void endFrame();

    /// Clears the default view to the given RGBA color and advances a frame.
    void renderFrame(std::uint32_t rgbaColor = 0x10141fff);

    /// Requests a back-buffer screenshot. bgfx writes it asynchronously a few
    /// frames later and appends ".tga" to `path`. Used for automated visual
    /// verification and debugging.
    void requestScreenshot(const std::string& path);

    std::uint32_t frameCount() const noexcept { return frameCount_; }

private:
    std::uint32_t resetFlags() const noexcept;
    void applyViewRects();

    bool initialized_ = false;
    bool vsync_ = true;
    int pixelWidth_ = 0;
    int pixelHeight_ = 0;
    void* nativeWindowHandle_ = nullptr;
    std::uint32_t frameCount_ = 0;
};

}  // namespace cw::renderer
