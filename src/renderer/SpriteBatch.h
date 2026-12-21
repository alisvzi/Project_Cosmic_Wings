#pragma once

#include "renderer/ShaderLibrary.h"
#include "renderer/Texture.h"

#include <algorithm>
#include <cmath>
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
    float blink = 0.0f;         // 0 = steady, >0: bright saturated hull lamps blink on/off
    float blinkSpeed = 2.2f;    // lamp blink rate in rad/s (varied per lamp in the shader)
    std::uint32_t rimColor = 0xFFFFFFFFu;  // packed rim/burn colour (alpha = tint)
};

/// Result of the per-vertex pseudo-3D sprite transform (see
/// transformSpriteCorner3D): projected offset from the sprite pivot plus the
/// per-vertex lighting passed to fs_sprite (diffuse shade and specular glint).
struct SpriteVertex3D {
    glm::vec2 offset{0.0f, 0.0f};
    float shade = 1.0f;
    float specular = 0.0f;
};

/// Applies a pseudo-3D transform to one quad corner (offset from the sprite's
/// pivot in world axes, before projection):
///   - `bank` rolls the quad around the screen-vertical (forward) axis, so a
///     ship banking left/right narrows like a real aircraft wing;
///   - `pitch` tilts it around the screen-horizontal axis (nose up/down);
///   - `perspective` (1/world unit, 0 = off) adds near/far scaling so the
///     dipping side shrinks and the rising side grows;
///   - lighting: a curved-hull normal tilts with the corner position and the
///     bank/pitch angles, producing a diffuse gradient across the sprite and a
///     specular glint on the side that catches the light (0 when flat).
/// A flat sprite (bank == 0 and pitch == 0) returns the input offset with
/// shade 1 and no specular, i.e. the original 2D sprite path.
inline SpriteVertex3D transformSpriteCorner3D(const glm::vec2& corner,
                                              const glm::vec2& halfSize, float bank, float pitch,
                                              float perspective) noexcept {
    SpriteVertex3D out;
    if (bank == 0.0f && pitch == 0.0f) {
        out.offset = corner;
        return out;
    }

    const float cosB = std::cos(bank);
    const float sinB = std::sin(bank);
    const float cosP = std::cos(pitch);
    const float sinP = std::sin(pitch);

    // Roll around Y (forward axis), then pitch around X.
    const float x1 = corner.x * cosB;
    const float z1 = -corner.x * sinB;
    const float y2 = corner.y * cosP - z1 * sinP;
    const float z2 = corner.y * sinP + z1 * cosP;

    // Pseudo-perspective: nearer corners (z2 < 0) grow, farther ones shrink.
    const float denom = std::max(0.35f, 1.0f - z2 * perspective);
    const float k = 1.0f / denom;
    out.offset = {x1 * k, y2 * k};

    // Curved-hull normal in the sprite's local frame.
    const float invHx = halfSize.x > 1.0e-4f ? 1.0f / halfSize.x : 0.0f;
    const float invHy = halfSize.y > 1.0e-4f ? 1.0f / halfSize.y : 0.0f;
    float nx = corner.x * invHx * 0.32f + sinB;
    float ny = corner.y * invHy * 0.16f - sinP;
    float nz = cosB * cosP;
    const float invLen = 1.0f / std::sqrt(nx * nx + ny * ny + nz * nz);
    nx *= invLen;
    ny *= invLen;
    nz *= invLen;

    // Directional key light from the upper left, in front of the hull.
    constexpr float kLx = -0.3504f;
    constexpr float kLy = 0.4506f;
    constexpr float kLz = 0.8210f;
    const float ndl = (nx * kLx + ny * kLy + nz * kLz) / kLz;  // 1.0 when flat
    out.shade = std::clamp(1.0f + 0.5f * (ndl - 1.0f), 0.60f, 1.30f);

    // Blinn-Phong glint, enabled only while tilted so flat sprites stay matte.
    constexpr float kHx = -0.1835f;
    constexpr float kHy = 0.2360f;
    constexpr float kHz = 0.9540f;
    const float tilt = std::min(1.0f, (std::fabs(sinB) + std::fabs(sinP)) * 2.5f);
    const float ndh = std::max(nx * kHx + ny * kHy + nz * kHz, 0.0f);
    const float spec = std::max(std::pow(ndh, 12.0f) - 0.30f, 0.0f) * 1.4f * tilt;
    out.specular = std::min(spec, 0.45f);
    return out;
}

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
    // Pseudo-3D orientation (see transformSpriteCorner3D). All zero = plain 2D quad.
    float bank = 0.0f;        // roll around the forward (screen-vertical) axis, radians
    float pitch = 0.0f;       // pitch around the screen-horizontal axis, radians
    float perspective = 0.0f; // near/far scaling strength, 1/world unit (0 = orthographic)
    // Offset from `position` to the pivot of the 3D transform; layered sprites
    // (e.g. hinged enemy parts) set this to the shared body centre so every
    // layer banks as one rigid canvas.
    glm::vec2 pivotOffset{0.0f, 0.0f};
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
    /// `lampMask` is an optional lamp map in the same UV space as `texture`
    /// (see tools/make_lamp_masks.py); when given, blinking lamps and the
    /// emissive pass are restricted to the pixels it marks. Passing null keeps
    /// the legacy luma-based emissive and disables blinking for the batch.
    void begin(std::uint8_t viewId, const ShaderHandles& shaders, const Texture& texture,
               BlendMode blend = BlendMode::Alpha, const Texture* lampMask = nullptr);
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
        float fx2[4];      // TEXCOORD3: shade, specular, blink, blinkSpeed
    };

    std::uint16_t indexBuffer_ = 0xFFFF;
    std::uint16_t defaultLampTexture_ = 0xFFFF;  // 1x1 white bound when no lamp map is active
    std::uint32_t maxQuads_ = 0;
    std::uint32_t quadCount_ = 0;
    std::uint32_t submittedQuads_ = 0;

    std::uint8_t viewId_ = 0;
    ShaderHandles shaders_{};
    std::uint16_t textureId_ = Texture::kInvalidId;
    std::uint16_t lampTextureId_ = Texture::kInvalidId;
    bool lampMaskActive_ = false;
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
