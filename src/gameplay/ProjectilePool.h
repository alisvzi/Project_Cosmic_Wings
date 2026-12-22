#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

namespace cw::gameplay {

/// One player projectile in the shared playfield. Beyond the Phase 5 fields it
/// carries the Phase 6 shot traits (pierce, splash, chain) and a bitmask of
/// enemies it already hit so a piercing shot never damages one enemy twice.
struct Projectile {
    glm::vec2 position{0.0f, 0.0f};
    glm::vec2 velocity{0.0f, 0.0f};
    float radius = 0.22f;
    float age = 0.0f;
    float lifetime = 2.4f;
    int damage = 10;
    int owner = -1;  // player slot that fired the shot
    bool alive = false;

    int pierce = 1;                 // enemies this shot can hit before retiring
    float splashRadius = 0.0f;      // > 0: explosive splash on impact
    float splashDamageScale = 0.6f; // splash damage as a fraction of shot damage
    int chainCount = 0;             // > 0: arcs to nearby enemies on impact
    float chainRange = 0.0f;
    float chainDamageScale = 0.6f;
    int visual = 0;                 // gameplay::ShotVisual
    std::array<std::uint64_t, 2> hitMask{};  // enemies already hit (128 slots)
    std::array<std::uint64_t, 2> hazardMask{};  // hazards already hit (128 slots, Phase 6d-2)
    bool courierHit = false;  // already damaged the bonus courier (Phase 6d-2B)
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
    std::vector<Projectile>& projectiles() noexcept { return projectiles_; }
    const std::vector<Projectile>& projectiles() const noexcept { return projectiles_; }

private:
    std::vector<Projectile> projectiles_;
    std::uint32_t activeCount_ = 0;
    std::uint32_t cursor_ = 0;
};

}  // namespace cw::gameplay
