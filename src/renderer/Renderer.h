#pragma once

#include "renderer/Camera2D.h"
#include "renderer/ShaderLibrary.h"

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
    /// renderHeight() and upscaled by the final presentation pass.
    float renderScale = 1.0f;
};

/// Tunables of the offscreen presentation pass (bloom, tonemap, grade, lens effects).
struct PostSettings {
    float bloomStrength = 0.55f;
    float bloomThreshold = 0.60f;
    float bloomKnee = 0.20f;
    float exposure = 1.0f;
    float vignette = 0.24f;
    float grain = 0.012f;
    float chromaticAberration = 0.35f; // scene texels of radial shift at the screen edge
    float scanlines = 0.0f;            // 0 disables the scanline overlay
    float saturation = 1.18f;          // luma-preserving saturation (1 = unchanged)
    float vibrance = 0.12f;            // extra saturation on low-chroma pixels (0..1)
    float contrast = 0.18f;            // smoothstep S-curve amount (0..1)
    float sharpen = 0.35f;             // contrast-adaptive sharpen amount (0 = off)
    bool fxaa = true;
};

/// Owns the bgfx device lifecycle. This is the only boundary allowed to call
/// bgfx directly; gameplay and UI code must never include bgfx headers.
class Renderer final {
public:
    /// View 0: fullscreen background (clip-space, no view transform).
    static constexpr std::uint8_t kBackgroundView = 0;
    /// View 1: 2.5D world (background → sprites/particles/meshes).
    static constexpr std::uint8_t kWorldView = 1;
    /// Presentation views: kBloomFirstView is the bloom prefilter (scene →
    /// bloom level 0), followed by kBloomLevels - 1 downsample views, then
    /// kBloomLevels - 1 upsample-combine views (smallest pair back up to
    /// level 0). The combined bloom is read by the final composite view.
    static constexpr std::uint8_t kBloomFirstView = 2;
    static constexpr int kBloomLevels = 5;
    static constexpr std::uint8_t kBloomUpsampleFirstView = 2 + kBloomLevels;
    /// Final composite view: scene target + combined bloom → backbuffer.
    static constexpr std::uint8_t kPostView = 12;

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

    /// Resizes the backbuffer (pixel dimensions, hi-DPI aware). Recreates the
    /// offscreen presentation targets when the post pipeline is active.
    void resize(int pixelWidth, int pixelHeight);

    /// Sets the internal scene resolution multiplier (clamped to
    /// [kMinRenderScale, kMaxRenderScale]); recreates the presentation targets.
    void setRenderScale(float scale) noexcept;
    float renderScale() const noexcept { return renderScale_; }

    /// Backbuffer size in pixels (window pixel size, hi-DPI aware).
    int pixelWidth() const noexcept { return pixelWidth_; }
    int pixelHeight() const noexcept { return pixelHeight_; }

    /// Internal scene target size in pixels: backbuffer size x renderScale.
    int renderWidth() const noexcept;
    int renderHeight() const noexcept;

    /// Enables the offscreen presentation pass (scene target → bloom chain →
    /// composite with FXAA, chromatic aberration, tonemap, vignette, grain).
    /// Until this is called with valid handles the scene renders straight to
    /// the backbuffer. Safe to call again after a resize.
    void setPostShaders(const ShaderHandles& shaders);
    bool postEnabled() const noexcept { return postEnabled_; }

    void setPostSettings(const PostSettings& settings) noexcept { settings_ = settings; }
    const PostSettings& postSettings() const noexcept { return settings_; }

    /// Starts a scene frame: configures the background/world view clear,
    /// rectangles and the world view transform from the supplied camera.
    /// Submit scene content between beginFrame() and endFrame().
    void beginFrame(const Camera2D& camera, std::uint32_t clearColor = 0x000000ff);

    /// Runs the presentation passes (when enabled) and presents the frame
    /// (bgfx::frame()).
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
    bool createFullscreenQuad();
    bool createPostTargets();
    void destroyPostTargets() noexcept;
    void submitPostPasses();

    bool initialized_ = false;
    bool vsync_ = true;
    float renderScale_ = 1.0f;
    int pixelWidth_ = 0;
    int pixelHeight_ = 0;
    void* nativeWindowHandle_ = nullptr;
    std::uint32_t frameCount_ = 0;

    // Presentation pipeline state (bgfx handles stored as 16-bit indices).
    bool postEnabled_ = false;
    ShaderHandles postShaders_{};
    PostSettings settings_{};
    std::uint16_t fsVb_ = 0xFFFF;
    std::uint16_t fsIb_ = 0xFFFF;
    std::uint16_t sceneFb_ = 0xFFFF;
    std::uint16_t sceneColor_ = 0xFFFF;
    std::uint16_t sceneDepth_ = 0xFFFF;
    std::uint16_t bloomTex_[kBloomLevels] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF};
    std::uint16_t bloomFb_[kBloomLevels] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF};
    std::uint16_t bloomUpTex_[kBloomLevels - 1] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF};
    std::uint16_t bloomUpFb_[kBloomLevels - 1] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF};
    int sceneW_ = 0;
    int sceneH_ = 0;
    int bloomW_[kBloomLevels] = {0, 0, 0, 0, 0};
    int bloomH_[kBloomLevels] = {0, 0, 0, 0, 0};
    int bloomUpW_[kBloomLevels - 1] = {0, 0, 0, 0};
    int bloomUpH_[kBloomLevels - 1] = {0, 0, 0, 0};
    bool hdrTargets_ = false;
};

}  // namespace cw::renderer
