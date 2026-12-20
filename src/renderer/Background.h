#pragma once

#include "renderer/ShaderLibrary.h"

#include <cstdint>
#include <string>

namespace cw::renderer {

/// Procedural fullscreen space background (starfield + nebula) rendered with
/// the built-in background shader directly in clip space.
class Background final {
public:
    Background() = default;
    ~Background();

    Background(const Background&) = delete;
    Background& operator=(const Background&) = delete;

    bool initialize(std::string* errorOut = nullptr);
    void shutdown() noexcept;
    bool isInitialized() const noexcept { return initialized_; }

    /// Submits the background to a view. The view must already have its clear
    /// and rectangle configured; no view transform is required.
    void render(std::uint8_t viewId, const ShaderHandles& shaders, float timeSeconds,
                float aspect, float starSpeed = 1.0f, float nebulaIntensity = 1.0f);

private:
    std::uint16_t vertexBuffer_ = 0xFFFF;
    std::uint16_t indexBuffer_ = 0xFFFF;
    bool initialized_ = false;
};

}  // namespace cw::renderer
