#include "renderer/Renderer.h"

#include <bgfx/bgfx.h>

namespace cw::renderer {

Renderer::~Renderer() {
    shutdown();
}

std::uint32_t Renderer::resetFlags() const noexcept {
    return vsync_ ? BGFX_RESET_VSYNC : BGFX_RESET_NONE;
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

    bgfx::setViewRect(0, 0, 0, static_cast<std::uint16_t>(pixelWidth_),
                      static_cast<std::uint16_t>(pixelHeight_));
}

void Renderer::renderFrame(std::uint32_t rgbaColor) {
    if (!initialized_) {
        return;
    }

    // A full-screen clear on view 0 needs no shader program in bgfx.
    bgfx::setViewClear(0, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, rgbaColor, 1.0f, 0);
    bgfx::setViewRect(0, 0, 0, static_cast<std::uint16_t>(pixelWidth_),
                      static_cast<std::uint16_t>(pixelHeight_));
    bgfx::touch(0);
    bgfx::frame();
    ++frameCount_;
}

}  // namespace cw::renderer
