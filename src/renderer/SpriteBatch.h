#pragma once

#include "renderer/ShaderLibrary.h"
#include "renderer/Texture.h"

#include <cstdint>
#include <string>
#include <vector>

#include <glm/glm.hpp>

namespace cw::renderer {

enum class BlendMode {
    Alpha,
    Additive,
};

/// Per-sprite graphical effects evaluated in fs_sprite (see the shader for
/// the channel layout). All fields default to a neutral, no-op pass-through,
/// so a SpriteDraw without fx renders exactly like the original sprite shader.
/// The values travel as extra vertex attributes, so mixing FX sprites in one
/// batch does not break batching.
struct SpriteFx {
    float posterize = 0.0f;     // 0 = off, else luminance bands (2..8) for a cel/flat look
    float saturation = 1.0f;    // 1 = unchanged
    float emissive = 0.0f;      // bright-pixel self-illumination (feeds the bloom chain)
    float rimStrength = 0.0f;   // neon inner-edge outline strength
    float scrollU = 0.0f;       // UV scroll U per second (energy flow, parallax)
    float scrollV = 0.0f;       // UV scroll V per second
    float dissolve = 0.0f;      // 0 = solid, 1 = fully dissolved (hot burn edge)
    float pulse = 0.0f;         // emissive pulse amplitude
    std::uint32_t rimColor = 0xFFFFFFFFu;  // packed rim/burn colour (alpha = tint)
};

/// One textured, coloured quad submitted to a SpriteBatch.
struct SpriteDraw {
    glm::vec2 position{0.0f, 0.0f};  // centre in world units
    glm::vec2 size{1.0f, 1.0f};      // width/height in world units
    float rotation = 0.0f;           // radians, counter-clockwise around the centre
    glm::vec2 uvMin{0.0f, 0.0f};     // top-left UV
    glm::vec2 uvMax{1.0f, 1.0f};     // bottom-right UV
    std::uint32_t color = 0xFFFFFFFFu;  // packed 0xAABBGGRR (vertex tint)
    float depth = 0.0f;                 // world-space z
    SpriteFx fx{};                      // optional per-sprite graphical FX
};

/// Packs an RGBA colour into the byte order bgfx vertex colour attributes use
/// on little-endian targets (0xAABBGGRR).
constexpr std::uint32_t packRgba(std::uint8_t r, std::uint8_t g, std::uint8_t b,
                                 std::uint8_t a = 255) noexcept {
    return (static_cast<std::uint32_t>(a) << 24) | (static_cast<std::uint32_t>(b) << 16) |
           (static_cast<std::uint32_t>(g) << 8) | static_cast<std::uint32_t>(r);
}

/// Batches textured quads and submits them with the built-in sprite shader.
/// Each flush allocates its own per-frame transient vertex buffer, so several
/// batches (and several begin()/end() segments) can be submitted within one
/// frame without overwriting each other's vertex data. Batches flush
/// automatically when full or when end()/begin() is called.
class SpriteBatch final {
public:
    /// Upper bound for maxQuads (16-bit index buffer).
    static constexpr std::uint32_t kMaxQuadsLimit = 16384;

    SpriteBatch() = default;
    ~SpriteBatch();

    SpriteBatch(const SpriteBatch&) = delete;
    SpriteBatch& operator=(const SpriteBatch&) = delete;

    bool initialize(std::uint32_t maxQuads = 4096, std::string* errorOut = nullptr);
    void shutdown() noexcept;
    bool isInitialized() const noexcept { return initialized_; }

    /// Starts a batch on a bgfx view with the given texture, shader set and
    /// blend mode. Calling begin() while a batch is active flushes it first.
    void begin(std::uint8_t viewId, const ShaderHandles& shaders, const Texture& texture,
               BlendMode blend = BlendMode::Alpha);
    void draw(const SpriteDraw& sprite);
    /// Time in seconds used by time-driven sprite FX (UV scroll, pulse).
    void setTimeSeconds(float seconds) noexcept { timeSeconds_ = seconds; }
    /// Flushes pending quads and closes the batch.
    void end();

    bool isDrawing() const noexcept { return drawing_; }
    std::uint32_t submittedQuads() const noexcept { return submittedQuads_; }

private:
    void flush();

    struct Vertex {
        float x;
        float y;
        float z;
        float u;
        float v;
        std::uint32_t color;
        float fx0[4];      // TEXCOORD1: posterize, saturation, emissive, rimStrength
        float fx1[4];      // TEXCOORD2: scrollU, scrollV, dissolve, pulse
        std::uint32_t fxColor;  // COLOR1: rim / burn colour
    };

    std::uint16_t indexBuffer_ = 0xFFFF;
    std::uint32_t maxQuads_ = 0;
    std::uint32_t quadCount_ = 0;
    std::uint32_t submittedQuads_ = 0;

    std::uint8_t viewId_ = 0;
    ShaderHandles shaders_{};
    std::uint16_t textureId_ = Texture::kInvalidId;
    int textureWidth_ = 1;
    int textureHeight_ = 1;
    float timeSeconds_ = 0.0f;
    BlendMode blend_ = BlendMode::Alpha;
    bool drawing_ = false;
    bool initialized_ = false;

    std::vector<Vertex> vertices_;
    std::vector<std::uint16_t> indices_;
};

}  // namespace cw::renderer
