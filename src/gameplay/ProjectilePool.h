#pragma once

#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

namespace cw::gameplay {

/// One player projectile in the shared playfield.
struct Projectile {
    glm::vec2 position{0.0f, 0.0f};
    glm::vec2 velocity{0.0f, 0.0f};
    float radius = 0.22f;
    float age = 0.0f;
    float lifetime = 2.4f;
    int damage = 10;
    int owner = -1;  // player slot that fired the shot
    bool alive = false;
};

/// Fixed-capacity projectile pool (no allocations in the update path).
class ProjectilePool final {
public:
    ProjectilePool() = default;

    /// Allocates `capacity` slots and clears the pool.
    void initialize(std::uint32_t capacity);
    void clear() noexcept;

    /// Activates the first free slot with the given prototype. Returns false
    /// when the pool is full.
    bool spawn(const Projectile& prototype) noexcept;

    /// Integrates live projectiles and retires them when they expire or leave
    /// the playfield (with a small margin so off-screen shots do not pop).
    void update(float dt, const glm::vec2& playfieldHalfExtents) noexcept;

    /// Removes and returns whether the projectile at `index` was alive (used by
    /// collision systems in later phases).
    bool retire(std::uint32_t index) noexcept;

    std::uint32_t activeCount() const noexcept { return activeCount_; }
    std::uint32_t capacity() const noexcept {
        return static_cast<std::uint32_t>(projectiles_.size());
    }
    const std::vector<Projectile>& projectiles() const noexcept { return projectiles_; }

private:
    std::vector<Projectile> projectiles_;
    std::uint32_t activeCount_ = 0;
    std::uint32_t cursor_ = 0;
};

}  // namespace cw::gameplay
