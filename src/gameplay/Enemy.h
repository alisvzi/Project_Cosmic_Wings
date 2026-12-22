#pragma once

#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

#include "gameplay/Sentinel.h"

namespace cw::gameplay {

/// Enemy archetypes: the three Phase 5 formation enemies plus the optional
/// Keldrax Sentry (Phase 6d-2C). Behaviour is driven by these archetypes;
/// tuning lives in GameplayConfig::enemies and GameplayConfig::sentinel.
enum class EnemyArchetype {
    Drone = 0,
    Weaver = 1,
    Lancer = 2,
    Sentinel = 3,
};

constexpr int kEnemyArchetypeCount = 4;

/// Per-archetype tuning loaded from GameplayConfig (`enemies` section).
struct EnemyTuning {
    int health = 20;
    float speed = 2.1f;            // downward formation speed (units/s)
    float radius = 0.55f;          // collision radius (units)
    int score = 100;               // shared score awarded on destruction
    float fireInterval = 2.4f;     // seconds between volleys
    float projectileSpeed = 8.0f;  // enemy shot speed (units/s)
    int projectileDamage = 10;     // damage per enemy shot
    float swayAmplitude = 0.5f;    // horizontal weave amplitude (units)
    float swayFrequency = 1.4f;    // weave frequency (rad/s)
};

/// One live enemy. Position is derived from its formation anchor and slot
/// offset every tick, so formations stay coherent while individual enemies
/// (Weavers) can add their own weave on top.
struct Enemy {
    EnemyArchetype archetype = EnemyArchetype::Drone;
    glm::vec2 position{0.0f, 0.0f};
    glm::vec2 velocity{0.0f, 0.0f};
    glm::vec2 slotOffset{0.0f, 0.0f};
    float radius = 0.55f;
    float age = 0.0f;
    float hitFlash = 0.0f;
    float fireCooldown = 0.0f;
    float fireInterval = 2.4f;
    int health = 1;
    int maxHealth = 1;
    int scoreValue = 100;
    int formationSlot = -1;
    int slot = 0;
    /// Courier escorts (Phase 6d-2B): ordinary enemies spawned outside any
    /// formation that flank the courier during its first traverse and break
    /// into ordinary attack movement afterwards. Retired without score when
    /// the courier resolves.
    bool escort = false;
    glm::vec2 escortOffset{0.0f, 0.0f};

    // Sentinel runtime state (Phase 6d-2C). Kept on the enemy so the ordinary
    // enemy pool owns its whole lifecycle; no parallel sentinel pool exists.
    SentinelState sentinelState = SentinelState::Entering;
    float armorAngle = 0.0f;          // degrees, centre of the protected arc
    float ventRemaining = 0.0f;       // > 0: armour retracted, core exposed
    float burstTimer = 0.0f;          // time until next shot / next cycle
    int burstRemaining = 0;           // shots left in the current burst
    float cycleTimer = 0.0f;          // recovery time before the next charge
    glm::vec2 aimPoint{0.0f, 0.0f};   // captured during the aiming telegraph
    int aimTarget = -1;               // last selected player (co-op alternation)
    float patrolCenterX = 0.0f;
    float patrolPhase = 0.0f;
    float anchorY = 0.0f;
    float fireRateScale = 1.0f;       // elite cycles are 1.12x faster
    float protectionSoundCooldown = 0.0f;
    bool patrol = false;
    bool elite = false;
    bool salvageEligible = true;
    bool withdrawRequested = false;
    bool alive = false;
};

/// Fixed-capacity enemy pool (no allocations while spawning).
class EnemyPool final {
public:
    EnemyPool() = default;

    void initialize(std::uint32_t capacity);
    void clear() noexcept;

    /// Activates the first free slot with the given prototype and returns its
    /// index, or -1 when the pool is full.
    int spawn(const Enemy& prototype) noexcept;

    /// Deactivates the enemy at `index`; returns false when it was not alive.
    bool retire(std::uint32_t index) noexcept;

    bool isAlive(std::uint32_t index) const noexcept;

    std::uint32_t activeCount() const noexcept { return activeCount_; }
    std::uint32_t capacity() const noexcept {
        return static_cast<std::uint32_t>(enemies_.size());
    }
    std::vector<Enemy>& enemies() noexcept { return enemies_; }
    const std::vector<Enemy>& enemies() const noexcept { return enemies_; }

private:
    std::vector<Enemy> enemies_;
    std::uint32_t activeCount_ = 0;
    std::uint32_t cursor_ = 0;
};

/// One enemy projectile (aimed shots, spreads and drones' straight drops).
struct EnemyShot {
    glm::vec2 position{0.0f, 0.0f};
    glm::vec2 velocity{0.0f, 0.0f};
    float radius = 0.26f;
    float age = 0.0f;
    float lifetime = 6.0f;
    int damage = 10;
    std::uint8_t archetype = 0;  // EnemyArchetype of the firer (selects the egg art)
    bool alive = false;
};

/// Fixed-capacity enemy projectile pool.
class EnemyShotPool final {
public:
    EnemyShotPool() = default;

    void initialize(std::uint32_t capacity);
    void clear() noexcept;
    bool spawn(const EnemyShot& prototype) noexcept;
    void update(float dt, const glm::vec2& playfieldHalfExtents) noexcept;
    bool retire(std::uint32_t index) noexcept;

    std::uint32_t activeCount() const noexcept { return activeCount_; }
    std::uint32_t capacity() const noexcept {
        return static_cast<std::uint32_t>(shots_.size());
    }
    const std::vector<EnemyShot>& shots() const noexcept { return shots_; }
    std::vector<EnemyShot>& shots() noexcept { return shots_; }

private:
    std::vector<EnemyShot> shots_;
    std::uint32_t activeCount_ = 0;
    std::uint32_t cursor_ = 0;
};

}  // namespace cw::gameplay
