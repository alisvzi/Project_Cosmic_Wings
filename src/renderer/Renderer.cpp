#include "renderer/Renderer.h"

#include <bgfx/bgfx.h>

#include <algorithm>
#include <cmath>

namespace cw::renderer {

namespace {
float clampRenderScale(float scale) noexcept {
    if (!(scale > 0.0f)) {
        return 1.0f;  // NaN or non-positive falls back to native resolution
    }
    return std::clamp(scale, Renderer::kMinRenderScale, Renderer::kMaxRenderScale);
}
}  // namespace

Renderer::~Renderer() {
    shutdown();
}

std::uint32_t Renderer::resetFlags() const noexcept {
    return vsync_ ? BGFX_RESET_VSYNC : BGFX_RESET_NONE;
}

void Renderer::applyViewRects() {
    const auto width = static_cast<std::uint16_t>(pixelWidth_);
    const auto height = static_cast<std::uint16_t>(pixelHeight_);
    bgfx::setViewRect(kBackgroundView, 0, 0, width, height);
    bgfx::setViewRect(kWorldView, 0, 0, width, height);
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
    applyViewRects();
    return true;
}

void Renderer::shutdown() noexcept {
    if (!initialized_) {
        return;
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

    applyViewRects();
}

void Renderer::setRenderScale(float scale) noexcept {
    renderScale_ = clampRenderScale(scale);
}

int Renderer::renderWidth() const noexcept {
    return std::max(1, static_cast<int>(std::lround(static_cast<double>(pixelWidth_) * renderScale_)));
}

int Renderer::renderHeight() const noexcept {
    return std::max(1, static_cast<int>(std::lround(static_cast<double>(pixelHeight_) * renderScale_)));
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

void Renderer::endFrame() {
    if (!initialized_) {
        return;
    }
    bgfx::frame();
    ++frameCount_;
}

void Renderer::renderFrame(std::uint32_t rgbaColor) {
    if (!initialized_) {
        return;
    }

    // A full-screen clear on view 0 needs no shader program in bgfx.
    applyViewRects();
    bgfx::setViewClear(0, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, rgbaColor, 1.0f, 0);
    bgfx::touch(0);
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
