#pragma once

#include "renderer/ShaderLibrary.h"
#include "renderer/SpriteBatch.h"
#include "renderer/Texture.h"

#include <cstdint>
#include <string>
#include <vector>

#include <glm/glm.hpp>

namespace cw::renderer {

/// Parameters for one emission call. All particles spawned by a single call
/// share the visual shape and randomise within the given ranges.
struct ParticleSpawnParams {
    glm::vec2 position{0.0f, 0.0f};
    float depth = 0.0f;

    float lifetimeMin = 0.3f;
    float lifetimeMax = 0.8f;

    float speedMin = 0.5f;
    float speedMax = 2.5f;
    /// Emission direction in radians; spread is the full cone width around it.
    float directionRad = 0.0f;
    float spreadRad = 6.2831853f;

    float sizeStart = 0.5f;
    float sizeEnd = 0.0f;

    float rotationSpeedMin = -2.0f;
    float rotationSpeedMax = 2.0f;

    glm::vec4 colorStart{1.0f, 1.0f, 1.0f, 1.0f};
    glm::vec4 colorEnd{1.0f, 0.4f, 0.1f, 0.0f};
};

struct Particle {
    glm::vec2 position{0.0f, 0.0f};
    glm::vec2 velocity{0.0f, 0.0f};
    float depth = 0.0f;
    float age = 0.0f;
    float lifetime = 1.0f;
    float rotation = 0.0f;
    float angularVelocity = 0.0f;
    float sizeStart = 0.5f;
    float sizeEnd = 0.0f;
    glm::vec4 colorStart{1.0f};
    glm::vec4 colorEnd{1.0f, 1.0f, 1.0f, 0.0f};
    bool alive = false;
};

/// Deterministic CPU particle simulation rendered as additive/alpha sprites
/// through a SpriteBatch. No bgfx types appear in this interface.
class ParticleSystem final {
public:
    ParticleSystem() = default;

    /// Allocates a fixed particle pool. Must be called before emit().
    bool initialize(std::uint32_t maxParticles = 2048, std::uint32_t seed = 0xC05A1C5u,
                    std::string* errorOut = nullptr);
    void shutdown() noexcept;
    void clear() noexcept;

    /// Spawns up to `count` particles. Returns how many were actually spawned
    /// (zero when the pool is full or uninitialised).
    std::uint32_t emit(const ParticleSpawnParams& params, std::uint32_t count);

    /// Advances the simulation. `dt` is clamped to a sane maximum to avoid
    /// huge jumps after a breakpoint or window drag.
    void update(float dt);

    /// Draws all live particles as textured quads using the built-in sprite
    /// shader through the supplied batch. The particle texture should be a
    /// soft radial glow. The caller must not have another batch open.
    void render(SpriteBatch& batch, std::uint8_t viewId, const ShaderHandles& shaders,
                const Texture& texture, BlendMode blend = BlendMode::Additive);

    std::uint32_t aliveCount() const noexcept;
    std::uint32_t capacity() const noexcept { return static_cast<std::uint32_t>(particles_.size()); }
    const std::vector<Particle>& particles() const noexcept { return particles_; }

private:
    std::uint32_t nextRandom() noexcept;
    float randomRange(float minValue, float maxValue) noexcept;

    std::vector<Particle> particles_;
    std::uint32_t aliveCount_ = 0;
    std::uint32_t rngState_ = 0xC05A1C5u;
    std::uint32_t cursor_ = 0;
    bool initialized_ = false;
};

}  // namespace cw::renderer
