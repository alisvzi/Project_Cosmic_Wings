#pragma once

#include <cstdint>
#include <string>

namespace cw::renderer {

/// Opaque bgfx handles (16-bit indices) exposed without bgfx headers.
struct ShaderHandles {
    std::uint16_t samplerUniform = 0xFFFF;
    std::uint16_t lampSamplerUniform = 0xFFFF;   // s_texLamp (optional lamp map)

    std::uint16_t spriteProgram = 0xFFFF;
    std::uint16_t spriteParamsUniform = 0xFFFF;  // u_spriteParams (flip, time, lampMap, 0)
    std::uint16_t spriteTexelUniform = 0xFFFF;   // u_spriteTexel (1/W, 1/H, W, H)

    std::uint16_t backgroundProgram = 0xFFFF;
    std::uint16_t bgParamsUniform = 0xFFFF;

    // Parallax background: three art layers composited in one fullscreen pass.
    std::uint16_t parallaxProgram = 0xFFFF;
    std::uint16_t parallaxParamsUniform = 0xFFFF;  // u_parallaxParams (time, aspect, drift, 0)
    std::uint16_t farLayerUniform = 0xFFFF;        // s_farLayer
    std::uint16_t midLayerUniform = 0xFFFF;        // s_midLayer
    std::uint16_t nearLayerUniform = 0xFFFF;       // s_nearLayer

    std::uint16_t meshProgram = 0xFFFF;
    std::uint16_t meshColorUniform = 0xFFFF;
    std::uint16_t meshLightDirUniform = 0xFFFF;
    std::uint16_t meshEmissiveUniform = 0xFFFF;  // u_meshEmissive (material emissive rgb, gain)
    std::uint16_t meshParamsUniform = 0xFFFF;    // u_meshParams (rim rgb, rim strength)
    std::uint16_t meshParams2Uniform = 0xFFFF;   // u_meshParams2 (time, blink, cel bands, spec)
    std::uint16_t meshAccentUniform = 0xFFFF;    // u_meshAccent (player accent rgb, strength)
    std::uint16_t meshMaterialUniform = 0xFFFF;  // u_meshMaterial (opacity, unlit FX flag, 0, 0)

    // Presentation (post-processing) pipeline: bloom prefilter, bloom
    // downsample, bloom upsample-combine and the final composite pass (all
    // fullscreen programs).
    std::uint16_t bloomPrefilterProgram = 0xFFFF;
    std::uint16_t bloomDownsampleProgram = 0xFFFF;
    std::uint16_t bloomUpsampleProgram = 0xFFFF;
    std::uint16_t postProgram = 0xFFFF;
    std::uint16_t sceneColorUniform = 0xFFFF;     // s_sceneColor
    std::uint16_t bloomSourceUniform = 0xFFFF;    // s_bloomSource
    std::uint16_t bloomHighUniform = 0xFFFF;      // s_bloomHigh
    std::uint16_t bloomCombinedUniform = 0xFFFF;  // s_bloom (combined bloom)
    std::uint16_t bloomParamsUniform = 0xFFFF;    // u_bloomParams
    std::uint16_t postParamsUniform = 0xFFFF;     // u_postParams
    std::uint16_t postParams2Uniform = 0xFFFF;    // u_postParams2
    std::uint16_t postParams3Uniform = 0xFFFF;    // u_postParams3
    std::uint16_t sceneTexelUniform = 0xFFFF;     // u_sceneTexel
};

/// Creates and owns the built-in shader programs from embedded binaries.
class ShaderLibrary final {
public:
    ShaderLibrary() = default;
    ~ShaderLibrary();

    ShaderLibrary(const ShaderLibrary&) = delete;
    ShaderLibrary& operator=(const ShaderLibrary&) = delete;

    bool initialize(std::string* errorOut = nullptr);
    void shutdown() noexcept;
    bool isInitialized() const noexcept { return initialized_; }

    const ShaderHandles& handles() const noexcept { return handles_; }

private:
    ShaderHandles handles_{};
    bool initialized_ = false;
};

}  // namespace cw::renderer
