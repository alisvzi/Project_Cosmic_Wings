#include "renderer/Renderer.h"

#include "core/Log.h"

#include <bgfx/bgfx.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace cw::renderer {
namespace {

constexpr const char* kLogCategory = "renderer";
constexpr std::uint16_t kInvalid = 0xFFFF;
// Render targets: sampled with clamp addressing and bgfx's default linear filter.
constexpr std::uint64_t kTargetFlags =
    BGFX_TEXTURE_RT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;
// Sampler flags for render-target textures bound in the presentation passes.
constexpr std::uint64_t kPostSamplerFlags = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;
// Blend weight of each upsampled smaller bloom level when it is combined with
// the next larger level (keeps the glow wide and smooth without over-brightening).
constexpr float kBloomUpsampleWeight = 0.55f;

float clampRenderScale(float scale) noexcept {
    if (!(scale > 0.0f)) {
        return 1.0f;  // NaN or non-positive falls back to native resolution
    }
    return std::clamp(scale, Renderer::kMinRenderScale, Renderer::kMaxRenderScale);
}

struct FullscreenVertex {
    float x;
    float y;
    float z;
    float u;
    float v;
};

}  // namespace

Renderer::~Renderer() {
    shutdown();
}

std::uint32_t Renderer::resetFlags() const noexcept {
    return vsync_ ? BGFX_RESET_VSYNC : BGFX_RESET_NONE;
}

void Renderer::applyViewRects() {
    if (postEnabled_) {
        const auto sceneWidth = static_cast<std::uint16_t>(sceneW_);
        const auto sceneHeight = static_cast<std::uint16_t>(sceneH_);
        bgfx::setViewFrameBuffer(kBackgroundView, bgfx::FrameBufferHandle{sceneFb_});
        bgfx::setViewRect(kBackgroundView, 0, 0, sceneWidth, sceneHeight);
        bgfx::setViewFrameBuffer(kWorldView, bgfx::FrameBufferHandle{sceneFb_});
        bgfx::setViewRect(kWorldView, 0, 0, sceneWidth, sceneHeight);
        for (int i = 0; i < kBloomLevels; ++i) {
            const auto view = static_cast<std::uint8_t>(kBloomFirstView + i);
            bgfx::setViewFrameBuffer(view, bgfx::FrameBufferHandle{bloomFb_[i]});
            bgfx::setViewRect(view, 0, 0, static_cast<std::uint16_t>(bloomW_[i]),
                              static_cast<std::uint16_t>(bloomH_[i]));
        }
        for (int i = 0; i < kBloomLevels - 1; ++i) {
            const auto view = static_cast<std::uint8_t>(kBloomUpsampleFirstView + i);
            bgfx::setViewFrameBuffer(view, bgfx::FrameBufferHandle{bloomUpFb_[i]});
            bgfx::setViewRect(view, 0, 0, static_cast<std::uint16_t>(bloomUpW_[i]),
                              static_cast<std::uint16_t>(bloomUpH_[i]));
        }
        bgfx::setViewFrameBuffer(kPostView, BGFX_INVALID_HANDLE);
        bgfx::setViewRect(kPostView, 0, 0, static_cast<std::uint16_t>(pixelWidth_),
                          static_cast<std::uint16_t>(pixelHeight_));
        return;
    }
    const auto width = static_cast<std::uint16_t>(pixelWidth_);
    const auto height = static_cast<std::uint16_t>(pixelHeight_);
    bgfx::setViewFrameBuffer(kBackgroundView, BGFX_INVALID_HANDLE);
    bgfx::setViewRect(kBackgroundView, 0, 0, width, height);
    bgfx::setViewFrameBuffer(kWorldView, BGFX_INVALID_HANDLE);
    bgfx::setViewRect(kWorldView, 0, 0, width, height);
}

bool Renderer::createFullscreenQuad() {
    static const FullscreenVertex kVertices[4] = {
        {-1.0f, 1.0f, 0.0f, 0.0f, 0.0f},
        {1.0f, 1.0f, 0.0f, 1.0f, 0.0f},
        {1.0f, -1.0f, 0.0f, 1.0f, 1.0f},
        {-1.0f, -1.0f, 0.0f, 0.0f, 1.0f},
    };
    static const std::uint16_t kIndices[6] = {0, 1, 2, 0, 2, 3};

    bgfx::VertexLayout layout;
    layout.begin()
        .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
        .end();

    const bgfx::VertexBufferHandle vb =
        bgfx::createVertexBuffer(bgfx::copy(kVertices, sizeof(kVertices)), layout);
    const bgfx::IndexBufferHandle ib =
        bgfx::createIndexBuffer(bgfx::copy(kIndices, sizeof(kIndices)), BGFX_BUFFER_NONE);
    if (!bgfx::isValid(vb) || !bgfx::isValid(ib)) {
        if (bgfx::isValid(vb)) bgfx::destroy(vb);
        if (bgfx::isValid(ib)) bgfx::destroy(ib);
        return false;
    }
    fsVb_ = vb.idx;
    fsIb_ = ib.idx;
    return true;
}

bool Renderer::createPostTargets() {
    destroyPostTargets();
    sceneW_ = renderWidth();
    sceneH_ = renderHeight();
    const auto width = static_cast<std::uint16_t>(sceneW_);
    const auto height = static_cast<std::uint16_t>(sceneH_);

    // Prefer half-float render targets so emissive sprite output above 1.0
    // survives into the bloom and tonemap; fall back to RGBA8 when the
    // backend cannot render to RGBA16F.
    const bgfx::Caps* caps = bgfx::getCaps();
    const bool hdr = caps != nullptr &&
                     (caps->formats[bgfx::TextureFormat::RGBA16F] &
                      BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER) != 0;
    const bgfx::TextureFormat::Enum colorFormat =
        hdr ? bgfx::TextureFormat::RGBA16F : bgfx::TextureFormat::RGBA8;
    hdrTargets_ = hdr;

    const bgfx::TextureHandle color = bgfx::createTexture2D(
        width, height, false, 1, colorFormat, kTargetFlags, nullptr);
    const bgfx::TextureHandle depth = bgfx::createTexture2D(
        width, height, false, 1, bgfx::TextureFormat::D24S8, kTargetFlags, nullptr);
    if (!bgfx::isValid(color) || !bgfx::isValid(depth)) {
        if (bgfx::isValid(color)) bgfx::destroy(color);
        if (bgfx::isValid(depth)) bgfx::destroy(depth);
        return false;
    }
    bgfx::TextureHandle attachments[2] = {color, depth};
    const bgfx::FrameBufferHandle sceneFb = bgfx::createFrameBuffer(2, attachments, false);
    if (!bgfx::isValid(sceneFb)) {
        bgfx::destroy(color);
        bgfx::destroy(depth);
        return false;
    }
    sceneFb_ = sceneFb.idx;
    sceneColor_ = color.idx;
    sceneDepth_ = depth.idx;

    for (int i = 0; i < kBloomLevels; ++i) {
        bloomW_[i] = std::max(1, sceneW_ >> (i + 1));
        bloomH_[i] = std::max(1, sceneH_ >> (i + 1));
        const bgfx::TextureHandle tex = bgfx::createTexture2D(
            static_cast<std::uint16_t>(bloomW_[i]), static_cast<std::uint16_t>(bloomH_[i]), false,
            1, colorFormat, kTargetFlags, nullptr);
        if (!bgfx::isValid(tex)) {
            destroyPostTargets();
            return false;
        }
        bgfx::TextureHandle attachment = tex;
        const bgfx::FrameBufferHandle fb = bgfx::createFrameBuffer(1, &attachment, false);
        if (!bgfx::isValid(fb)) {
            bgfx::destroy(tex);
            destroyPostTargets();
            return false;
        }
        bloomTex_[i] = tex.idx;
        bloomFb_[i] = fb.idx;
    }
    // Upsample-combine targets for levels 0..N-2 (level N-1 is the seed).
    for (int i = 0; i < kBloomLevels - 1; ++i) {
        bloomUpW_[i] = bloomW_[i];
        bloomUpH_[i] = bloomH_[i];
        const bgfx::TextureHandle tex = bgfx::createTexture2D(
            static_cast<std::uint16_t>(bloomUpW_[i]), static_cast<std::uint16_t>(bloomUpH_[i]),
            false, 1, colorFormat, kTargetFlags, nullptr);
        if (!bgfx::isValid(tex)) {
            destroyPostTargets();
            return false;
        }
        bgfx::TextureHandle attachment = tex;
        const bgfx::FrameBufferHandle fb = bgfx::createFrameBuffer(1, &attachment, false);
        if (!bgfx::isValid(fb)) {
            bgfx::destroy(tex);
            destroyPostTargets();
            return false;
        }
        bloomUpTex_[i] = tex.idx;
        bloomUpFb_[i] = fb.idx;
    }
    return true;
}

void Renderer::destroyPostTargets() noexcept {
    for (int i = 0; i < kBloomLevels - 1; ++i) {
        if (bloomUpFb_[i] != kInvalid) {
            bgfx::destroy(bgfx::FrameBufferHandle{bloomUpFb_[i]});
            bloomUpFb_[i] = kInvalid;
        }
        if (bloomUpTex_[i] != kInvalid) {
            bgfx::destroy(bgfx::TextureHandle{bloomUpTex_[i]});
            bloomUpTex_[i] = kInvalid;
        }
        bloomUpW_[i] = 0;
        bloomUpH_[i] = 0;
    }
    for (int i = 0; i < kBloomLevels; ++i) {
        if (bloomFb_[i] != kInvalid) {
            bgfx::destroy(bgfx::FrameBufferHandle{bloomFb_[i]});
            bloomFb_[i] = kInvalid;
        }
        if (bloomTex_[i] != kInvalid) {
            bgfx::destroy(bgfx::TextureHandle{bloomTex_[i]});
            bloomTex_[i] = kInvalid;
        }
        bloomW_[i] = 0;
        bloomH_[i] = 0;
    }
    if (sceneFb_ != kInvalid) {
        bgfx::destroy(bgfx::FrameBufferHandle{sceneFb_});
        sceneFb_ = kInvalid;
    }
    if (sceneColor_ != kInvalid) {
        bgfx::destroy(bgfx::TextureHandle{sceneColor_});
        sceneColor_ = kInvalid;
    }
    if (sceneDepth_ != kInvalid) {
        bgfx::destroy(bgfx::TextureHandle{sceneDepth_});
        sceneDepth_ = kInvalid;
    }
    sceneW_ = 0;
    sceneH_ = 0;
    hdrTargets_ = false;
}

bool Renderer::initialize(const RendererDesc& desc, std::string* errorOut) {
    if (initialized_) {
        return true;
    }
    if (desc.nativeWindowHandle == nullptr) {
        if (errorOut != nullptr) {
            *errorOut = "native window handle is null";
        }
        return false;
    }

    pixelWidth_ = desc.pixelWidth > 0 ? desc.pixelWidth : 1;
    pixelHeight_ = desc.pixelHeight > 0 ? desc.pixelHeight : 1;
    vsync_ = desc.vsync;
    renderScale_ = clampRenderScale(desc.renderScale);
    nativeWindowHandle_ = desc.nativeWindowHandle;

    // bgfx (current master) carries the main window in Init::swapChain; the
    // legacy PlatformData::nwh / Init::resolution fields were removed.
    bgfx::Init init;
    init.type = bgfx::RendererType::Count;  // automatic backend selection
    init.vendorId = BGFX_PCI_ID_NONE;
    init.platformData.type = bgfx::NativeWindowHandleType::Default;
    init.swapChain.nwh = nativeWindowHandle_;
    init.swapChain.ndt = nullptr;
    init.swapChain.width = static_cast<std::uint32_t>(pixelWidth_);
    init.swapChain.height = static_cast<std::uint32_t>(pixelHeight_);
    init.swapChain.flags = BGFX_SWAP_CHAIN_NONE;
    init.reset = resetFlags();

    if (!bgfx::init(init)) {
        if (errorOut != nullptr) {
            *errorOut = "bgfx::init failed (no supported renderer backend?)";
        }
        return false;
    }

    initialized_ = true;
    frameCount_ = 0;
    if (!createFullscreenQuad()) {
        if (errorOut != nullptr) {
            *errorOut = "failed to create presentation fullscreen quad";
        }
        shutdown();
        return false;
    }
    applyViewRects();
    return true;
}

void Renderer::shutdown() noexcept {
    if (!initialized_) {
        return;
    }
    destroyPostTargets();
    postEnabled_ = false;
    if (fsVb_ != kInvalid) {
        bgfx::destroy(bgfx::VertexBufferHandle{fsVb_});
        fsVb_ = kInvalid;
    }
    if (fsIb_ != kInvalid) {
        bgfx::destroy(bgfx::IndexBufferHandle{fsIb_});
        fsIb_ = kInvalid;
    }
    bgfx::shutdown();
    initialized_ = false;
    nativeWindowHandle_ = nullptr;
}

void Renderer::resize(int pixelWidth, int pixelHeight) {
    if (!initialized_) {
        return;
    }
    pixelWidth_ = pixelWidth > 0 ? pixelWidth : 1;
    pixelHeight_ = pixelHeight > 0 ? pixelHeight : 1;

    bgfx::SwapChain swapChain;
    swapChain.nwh = nativeWindowHandle_;
    swapChain.ndt = nullptr;
    swapChain.width = static_cast<std::uint32_t>(pixelWidth_);
    swapChain.height = static_cast<std::uint32_t>(pixelHeight_);
    swapChain.flags = BGFX_SWAP_CHAIN_NONE;
    bgfx::reset(resetFlags(), &swapChain);

    if (postEnabled_ && !createPostTargets()) {
        postEnabled_ = false;
        core::Log::warn(kLogCategory, "presentation targets could not be recreated after resize");
    }
    applyViewRects();
}

void Renderer::setRenderScale(float scale) noexcept {
    const float clamped = clampRenderScale(scale);
    if (clamped == renderScale_) {
        return;
    }
    renderScale_ = clamped;
    if (initialized_) {
        if (postEnabled_ && !createPostTargets()) {
            postEnabled_ = false;
            core::Log::warn(kLogCategory, "presentation targets could not be recreated after scale change");
        }
        applyViewRects();
    }
}

int Renderer::renderWidth() const noexcept {
    return std::max(1, static_cast<int>(std::lround(static_cast<double>(pixelWidth_) * renderScale_)));
}

int Renderer::renderHeight() const noexcept {
    return std::max(1, static_cast<int>(std::lround(static_cast<double>(pixelHeight_) * renderScale_)));
}

void Renderer::setPostShaders(const ShaderHandles& shaders) {
    postShaders_ = shaders;
    postEnabled_ = false;

    bool valid = shaders.bloomPrefilterProgram != kInvalid &&
                 shaders.bloomDownsampleProgram != kInvalid &&
                 shaders.bloomUpsampleProgram != kInvalid && shaders.postProgram != kInvalid &&
                 shaders.sceneColorUniform != kInvalid && shaders.bloomSourceUniform != kInvalid &&
                 shaders.bloomHighUniform != kInvalid && shaders.bloomCombinedUniform != kInvalid &&
                 shaders.bloomParamsUniform != kInvalid && shaders.postParamsUniform != kInvalid &&
                 shaders.postParams2Uniform != kInvalid && shaders.postParams3Uniform != kInvalid &&
                 shaders.sceneTexelUniform != kInvalid;
    if (!initialized_ || !valid || fsVb_ == kInvalid || fsIb_ == kInvalid) {
        applyViewRects();
        return;
    }

    postEnabled_ = createPostTargets();
    if (postEnabled_) {
        bgfx::setViewName(kBackgroundView, "scene-background");
        bgfx::setViewName(kWorldView, "scene-world");
        for (int i = 0; i < kBloomLevels; ++i) {
            bgfx::setViewName(static_cast<bgfx::ViewId>(kBloomFirstView + i),
                              i == 0 ? "bloom-prefilter" : "bloom-downsample");
        }
        for (int i = 0; i < kBloomLevels - 1; ++i) {
            bgfx::setViewName(static_cast<bgfx::ViewId>(kBloomUpsampleFirstView + i),
                              "bloom-upsample");
        }
        bgfx::setViewName(kPostView, "post-composite");
        core::Log::info(kLogCategory,
                        "post pipeline enabled: scene target " + std::to_string(sceneW_) + "x" +
                            std::to_string(sceneH_) + " (" +
                            (hdrTargets_ ? "HDR RGBA16F" : "LDR RGBA8") + "), " +
                            std::to_string(kBloomLevels) + " bloom levels, " +
                            std::to_string(kBloomLevels - 1) + " upsample passes, backbuffer " +
                            std::to_string(pixelWidth_) + "x" + std::to_string(pixelHeight_));
    } else {
        core::Log::warn(kLogCategory,
                        "post pipeline unavailable: failed to create presentation targets");
    }
    applyViewRects();
}

void Renderer::beginFrame(const Camera2D& camera, std::uint32_t clearColor) {
    if (!initialized_) {
        return;
    }

    applyViewRects();

    // Background view: cleared and always touched so the clear happens even
    // when no scene submits a draw to it.
    bgfx::setViewClear(kBackgroundView, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, clearColor,
                       1.0f, 0);
    bgfx::touch(kBackgroundView);

    // World view: depth cleared, colour left to the background; camera
    // transform maps the 32x18 world playfield onto the viewport.
    bgfx::setViewClear(kWorldView, BGFX_CLEAR_DEPTH, 0, 1.0f, 0);
    bgfx::touch(kWorldView);
    const glm::mat4 view = camera.view();
    const glm::mat4 projection = camera.projection(bgfx::getCaps()->homogeneousDepth);
    bgfx::setViewTransform(kWorldView, &view[0][0], &projection[0][0]);
}

void Renderer::submitPostPasses() {
    const auto submitFullscreen = [this](std::uint8_t view, std::uint16_t program) {
        bgfx::setVertexBuffer(0, bgfx::VertexBufferHandle{fsVb_});
        bgfx::setIndexBuffer(bgfx::IndexBufferHandle{fsIb_});
        bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
        bgfx::submit(view, bgfx::ProgramHandle{program});
    };
    const float sceneW = static_cast<float>(sceneW_);
    const float sceneH = static_cast<float>(sceneH_);

    // Bloom level 0: bright-pass prefilter of the scene target at half resolution.
    {
        const float params[4] = {settings_.bloomThreshold, settings_.bloomKnee, 1.0f / sceneW,
                                 1.0f / sceneH};
        bgfx::setUniform(bgfx::UniformHandle{postShaders_.bloomParamsUniform}, params);
        bgfx::setTexture(0, bgfx::UniformHandle{postShaders_.sceneColorUniform},
                         bgfx::TextureHandle{sceneColor_}, kPostSamplerFlags);
        submitFullscreen(kBloomFirstView, postShaders_.bloomPrefilterProgram);
    }

    // Bloom levels 1..N-1: progressive 13-tap downsample blur.
    for (int i = 1; i < kBloomLevels; ++i) {
        const float params[4] = {1.0f / static_cast<float>(bloomW_[i - 1]),
                                 1.0f / static_cast<float>(bloomH_[i - 1]), 0.0f, 0.0f};
        bgfx::setUniform(bgfx::UniformHandle{postShaders_.bloomParamsUniform}, params);
        bgfx::setTexture(0, bgfx::UniformHandle{postShaders_.bloomSourceUniform},
                         bgfx::TextureHandle{bloomTex_[i - 1]}, kPostSamplerFlags);
        submitFullscreen(static_cast<std::uint8_t>(kBloomFirstView + i),
                         postShaders_.bloomDownsampleProgram);
    }

    // Upsample-combine: from the smallest pair back up to level 0, each pass
    // tent-filters the next smaller level and adds the current level's
    // downsample target into the matching upsample target.
    for (int k = kBloomLevels - 2; k >= 0; --k) {
        const bool lowIsDownsample = (k == kBloomLevels - 2);
        const std::uint16_t lowTex = lowIsDownsample ? bloomTex_[k + 1] : bloomUpTex_[k + 1];
        const int lowW = lowIsDownsample ? bloomW_[k + 1] : bloomUpW_[k + 1];
        const int lowH = lowIsDownsample ? bloomH_[k + 1] : bloomUpH_[k + 1];
        const float params[4] = {1.0f / static_cast<float>(lowW),
                                 1.0f / static_cast<float>(lowH), kBloomUpsampleWeight, 1.0f};
        bgfx::setUniform(bgfx::UniformHandle{postShaders_.bloomParamsUniform}, params);
        bgfx::setTexture(0, bgfx::UniformHandle{postShaders_.bloomSourceUniform},
                         bgfx::TextureHandle{lowTex}, kPostSamplerFlags);
        bgfx::setTexture(1, bgfx::UniformHandle{postShaders_.bloomHighUniform},
                         bgfx::TextureHandle{bloomTex_[k]}, kPostSamplerFlags);
        const auto view = static_cast<std::uint8_t>(kBloomUpsampleFirstView + (kBloomLevels - 2 - k));
        submitFullscreen(view, postShaders_.bloomUpsampleProgram);
    }

    // Composite: scene + combined bloom -> backbuffer.
    {
        const float params0[4] = {settings_.bloomStrength, settings_.exposure, settings_.vignette,
                                  settings_.grain};
        const float params1[4] = {settings_.chromaticAberration,
                                  static_cast<float>(frameCount_) * 0.37f,
                                  settings_.fxaa ? 1.0f : 0.0f, settings_.scanlines};
        const float params2[4] = {1.0f / sceneW, 1.0f / sceneH, sceneW, sceneH};
        const float params3[4] = {settings_.saturation, settings_.contrast, settings_.sharpen,
                                  settings_.vibrance};
        bgfx::setUniform(bgfx::UniformHandle{postShaders_.postParamsUniform}, params0);
        bgfx::setUniform(bgfx::UniformHandle{postShaders_.postParams2Uniform}, params1);
        bgfx::setUniform(bgfx::UniformHandle{postShaders_.sceneTexelUniform}, params2);
        bgfx::setUniform(bgfx::UniformHandle{postShaders_.postParams3Uniform}, params3);
        bgfx::setTexture(0, bgfx::UniformHandle{postShaders_.sceneColorUniform},
                         bgfx::TextureHandle{sceneColor_}, kPostSamplerFlags);
        bgfx::setTexture(1, bgfx::UniformHandle{postShaders_.bloomCombinedUniform},
                         bgfx::TextureHandle{bloomUpTex_[0]}, kPostSamplerFlags);
        submitFullscreen(kPostView, postShaders_.postProgram);
    }
}

void Renderer::endFrame() {
    if (!initialized_) {
        return;
    }
    if (postEnabled_) {
        applyViewRects();
        submitPostPasses();
    }
    bgfx::frame();
    ++frameCount_;
}

void Renderer::renderFrame(std::uint32_t rgbaColor) {
    if (!initialized_) {
        return;
    }

    // A full-screen clear needs no shader program in bgfx. With the post
    // pipeline active views 0/1 target the scene framebuffer, so the
    // backbuffer is cleared through the composite view instead.
    applyViewRects();
    const std::uint8_t clearView = postEnabled_ ? kPostView : kBackgroundView;
    bgfx::setViewClear(clearView, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, rgbaColor, 1.0f, 0);
    bgfx::touch(clearView);
    bgfx::frame();
    ++frameCount_;
}

void Renderer::requestScreenshot(const std::string& path) {
    if (!initialized_ || path.empty()) {
        return;
    }
    // bgfx writes the back buffer asynchronously a frame or two later and
    // appends ".tga" to the supplied base path.
    bgfx::requestScreenShot(BGFX_INVALID_HANDLE, path.c_str());
}

}  // namespace cw::renderer
