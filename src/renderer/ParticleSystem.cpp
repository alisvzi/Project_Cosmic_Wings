#include "renderer/ParticleSystem.h"

#include <algorithm>
#include <cmath>

namespace cw::renderer {
namespace {

void setError(std::string* errorOut, const std::string& message) {
    if (errorOut != nullptr) {
        *errorOut = message;
    }
}

std::uint32_t packColor(const glm::vec4& color) {
    const auto channel = [](float value) -> std::uint8_t {
        return static_cast<std::uint8_t>(std::clamp(value, 0.0f, 1.0f) * 255.0f + 0.5f);
    };
    return packRgba(channel(color.r), channel(color.g), channel(color.b), channel(color.a));
}

}  // namespace

bool ParticleSystem::initialize(std::uint32_t maxParticles, std::uint32_t seed,
                                std::string* errorOut) {
    if (maxParticles == 0 || maxParticles > 65536) {
        setError(errorOut, "ParticleSystem maxParticles out of range (1..65536)");
        return false;
    }
    particles_.assign(maxParticles, Particle{});
    aliveCount_ = 0;
    cursor_ = 0;
    rngState_ = seed != 0 ? seed : 0xC05A1C5u;
    initialized_ = true;
    return true;
}

void ParticleSystem::shutdown() noexcept {
    particles_.clear();
    aliveCount_ = 0;
    cursor_ = 0;
    initialized_ = false;
}

void ParticleSystem::clear() noexcept {
    for (Particle& particle : particles_) {
        particle.alive = false;
    }
    aliveCount_ = 0;
    cursor_ = 0;
}

std::uint32_t ParticleSystem::nextRandom() noexcept {
    // xorshift32: fast, deterministic across platforms.
    std::uint32_t x = rngState_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState_ = x;
    return x;
}

float ParticleSystem::randomRange(float minValue, float maxValue) noexcept {
    const float unit = static_cast<float>(nextRandom() & 0x00FFFFFFu) / 16777216.0f;
    return minValue + (maxValue - minValue) * unit;
}

std::uint32_t ParticleSystem::emit(const ParticleSpawnParams& params, std::uint32_t count) {
    if (!initialized_ || count == 0 || particles_.empty()) {
        return 0;
    }
    const std::uint32_t capacity = static_cast<std::uint32_t>(particles_.size());
    std::uint32_t spawned = 0;
    const std::uint32_t start = cursor_;

    for (std::uint32_t attempt = 0; attempt < capacity && spawned < count; ++attempt) {
        const std::uint32_t index = (start + attempt) % capacity;
        Particle& particle = particles_[index];
        if (particle.alive) {
            continue;
        }

        const float lifetime = randomRange(params.lifetimeMin, params.lifetimeMax);
        const float speed = randomRange(params.speedMin, params.speedMax);
        const float angle =
            params.directionRad + randomRange(-params.spreadRad * 0.5f, params.spreadRad * 0.5f);

        particle.position = params.position;
        particle.velocity = glm::vec2(std::cos(angle), std::sin(angle)) * speed;
        particle.depth = params.depth;
        particle.age = 0.0f;
        particle.lifetime = std::max(lifetime, 0.001f);
        particle.rotation = randomRange(0.0f, 6.2831853f);
        particle.angularVelocity = randomRange(params.rotationSpeedMin, params.rotationSpeedMax);
        particle.sizeStart = params.sizeStart;
        particle.sizeEnd = params.sizeEnd;
        particle.colorStart = params.colorStart;
        particle.colorEnd = params.colorEnd;
        particle.alive = true;

        ++spawned;
        ++aliveCount_;
        cursor_ = (index + 1) % capacity;
    }
    return spawned;
}

void ParticleSystem::update(float dt) {
    if (!initialized_ || dt <= 0.0f) {
        return;
    }
    dt = std::min(dt, 0.1f);
    for (Particle& particle : particles_) {
        if (!particle.alive) {
            continue;
        }
        particle.age += dt;
        if (particle.age >= particle.lifetime) {
            particle.alive = false;
            if (aliveCount_ > 0) {
                --aliveCount_;
            }
            continue;
        }
        particle.position += particle.velocity * dt;
        particle.rotation += particle.angularVelocity * dt;
    }
}

std::uint32_t ParticleSystem::aliveCount() const noexcept {
    return aliveCount_;
}

void ParticleSystem::render(SpriteBatch& batch, std::uint8_t viewId,
                            const ShaderHandles& shaders, const Texture& texture,
                            BlendMode blend) {
    if (!initialized_ || aliveCount_ == 0 || !texture.isValid()) {
        return;
    }

    batch.begin(viewId, shaders, texture, blend);
    for (const Particle& particle : particles_) {
        if (!particle.alive) {
            continue;
        }
        const float t = std::clamp(particle.age / particle.lifetime, 0.0f, 1.0f);
        const float size = particle.sizeStart + (particle.sizeEnd - particle.sizeStart) * t;
        if (size <= 0.0f) {
            continue;
        }
        const glm::vec4 color =
            particle.colorStart + (particle.colorEnd - particle.colorStart) * t;

        SpriteDraw sprite;
        sprite.position = particle.position;
        sprite.size = glm::vec2(size, size);
        sprite.rotation = particle.rotation;
        sprite.color = packColor(color);
        sprite.depth = particle.depth;
        batch.draw(sprite);
    }
    batch.end();
}

}  // namespace cw::renderer
