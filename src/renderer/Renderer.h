#pragma once

#include "renderer/Camera2D.h"

#include <cstdint>
#include <string>

namespace cw::renderer {

struct RendererDesc {
    void* nativeWindowHandle = nullptr;
    int pixelWidth = 1920;
    int pixelHeight = 1080;
    bool vsync = true;
    /// Internal scene resolution multiplier (0.5 = performance, 1.0 = native,
    /// 1.5 = supersampling for 2K/4K crispness). The backbuffer always stays at
    /// the window's pixel size; the scene target is sized renderWidth() x
    /// renderHeight() once the offscreen presentation pass is active.
    float renderScale = 1.0f;
};

/// Owns the bgfx device lifecycle. This is the only boundary allowed to call
/// bgfx directly; gameplay and UI code must never include bgfx headers.
class Renderer final {
public:
    /// View 0: fullscreen background (clip-space, no view transform).
    static constexpr std::uint8_t kBackgroundView = 0;
    /// View 1: 2.5D world (background → sprites/particles/meshes).
    static constexpr std::uint8_t kWorldView = 1;

    /// Allowed range for RendererDesc::renderScale / setRenderScale().
    static constexpr float kMinRenderScale = 0.5f;
    static constexpr float kMaxRenderScale = 2.0f;

    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool initialize(const RendererDesc& desc, std::string* errorOut = nullptr);
    void shutdown() noexcept;

    bool isInitialized() const noexcept { return initialized_; }

    /// Resizes the backbuffer (pixel dimensions, hi-DPI aware).
    void resize(int pixelWidth, int pixelHeight);

    /// Sets the internal scene resolution multiplier (clamped to
    /// [kMinRenderScale, kMaxRenderScale]).
    void setRenderScale(float scale) noexcept;
    float renderScale() const noexcept { return renderScale_; }

    /// Backbuffer size in pixels (window pixel size, hi-DPI aware).
    int pixelWidth() const noexcept { return pixelWidth_; }
    int pixelHeight() const noexcept { return pixelHeight_; }

    /// Internal scene target size in pixels: backbuffer size x renderScale.
    int renderWidth() const noexcept;
    int renderHeight() const noexcept;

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
    float renderScale_ = 1.0f;
    int pixelWidth_ = 0;
    int pixelHeight_ = 0;
    void* nativeWindowHandle_ = nullptr;
    std::uint32_t frameCount_ = 0;
};

}  // namespace cw::renderer
