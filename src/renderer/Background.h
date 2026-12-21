#pragma once

#include "renderer/ShaderLibrary.h"
#include "renderer/Texture.h"

#include <array>
#include <cstdint>
#include <filesystem>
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

    /// Loads the three delivered parallax layers (far, mid, near — each a
    /// 16:9 RGBA raster) and switches render() from the procedural starfield
    /// to the layered parallax pass. All three must load; on failure the
    /// procedural background stays active.
    bool loadParallaxLayers(const std::array<std::filesystem::path, 3>& layerPaths,
                            std::string* errorOut = nullptr);
    bool hasParallaxLayers() const noexcept { return parallaxReady_; }

    /// Submits the background to a view. The view must already have its clear
    /// and rectangle configured; no view transform is required.
    void render(std::uint8_t viewId, const ShaderHandles& shaders, float timeSeconds,
                float aspect, float starSpeed = 1.0f, float nebulaIntensity = 1.0f);

private:
    std::uint16_t vertexBuffer_ = 0xFFFF;
    std::uint16_t indexBuffer_ = 0xFFFF;
    bool initialized_ = false;
    std::array<Texture, 3> layers_;  // far, mid, near
    bool parallaxReady_ = false;
};

}  // namespace cw::renderer
