#pragma once

#include "gameplay/GameplayConfig.h"

#include <cstdint>

#include <glm/glm.hpp>

namespace cw::gameplay {

/// Life-cycle of one player's ship. A destroyed ship either waits to respawn
/// (while the shared life pool has lives left) or stays out for the session.
enum class PlayerLifeState {
    Active,
    Respawning,
    Defeated,
};

struct WeaponState {
    int level = 1;
    float damage = 10.0f;
    float fireInterval = 0.16f;
    float projectileSpeed = 26.0f;
};

struct SpecialState {
    float cooldown = 0.0f;
    float cooldownDuration = 8.0f;
    float activeTime = 0.0f;
    float activeDuration = 3.0f;
};

/// One reusable player ship. Both co-op slots are instances of this class;
/// there is no separate Player 1 / Player 2 code path. Holds only simulation
/// state (no SDL3/bgfx) so it is fully unit-testable.
class Player final {
public:
    Player() = default;

    /// Resets the ship for a new session at `spawn` with full health/shield.
    void reset(int playerIndex, const GameplayConfig& config, const glm::vec2& spawn,
               float invulnerabilitySeconds);

    /// Advances timers (cooldowns, invulnerability, special, respawn countdown).
    void tick(float dt) noexcept;

    /// Integrates movement input (length <= 1) and clamps to the playfield.
    void applyMovement(const glm::vec2& move, float dt, const GameplayTuning& tuning) noexcept;

    // --- Weapon ------------------------------------------------------------
    bool canFire() const noexcept { return isAlive() && fireCooldown_ <= 0.0f; }
    /// Consumes a shot: applies the (overdrive-adjusted) cooldown and records
    /// the shot. The session spawns the projectile using currentDamage().
    void consumeFire() noexcept;
    float currentDamage() const noexcept;

    // --- Special ability (overdrive) ---------------------------------------
    bool canActivateSpecial() const noexcept;
    /// Starts overdrive when alive, off cooldown and not already active.
    bool tryActivateSpecial() noexcept;
    bool isOverdriveActive() const noexcept { return special_.activeTime > 0.0f; }

    // --- Damage / life cycle ------------------------------------------------
    /// Applies damage (shield absorbs first). Returns true when this hit
    /// destroys the ship (health reaches zero). Invulnerable or inactive ships
    /// ignore damage. Does not change the life state; the session owns that.
    bool takeDamage(int amount) noexcept;
    /// Called by the session after a destroying hit while lives remain.
    void beginRespawn(float delaySeconds) noexcept;
    /// True once the respawn countdown has elapsed.
    bool isRespawnDue() const noexcept {
        return state_ == PlayerLifeState::Respawning && respawnTimer_ <= 0.0f;
    }
    /// Brings a respawning ship back with full health/shield and protection.
    void respawn(const glm::vec2& spawn, float invulnerabilitySeconds) noexcept;
    /// Permanently removes the ship for the rest of the session.
    void markDefeated() noexcept;

    // --- Observation ---------------------------------------------------------
    int index() const noexcept { return index_; }
    PlayerLifeState state() const noexcept { return state_; }
    bool isAlive() const noexcept { return state_ == PlayerLifeState::Active; }
    bool isInvulnerable() const noexcept { return invulnerableTime_ > 0.0f; }
    float invulnerableTime() const noexcept { return invulnerableTime_; }
    float respawnTimer() const noexcept { return respawnTimer_; }
    float fireCooldown() const noexcept { return fireCooldown_; }
    float effectiveFireInterval() const noexcept;
    float muzzleFlashTime() const noexcept { return muzzleFlashTime_; }

    const glm::vec2& position() const noexcept { return position_; }
    const glm::vec2& velocity() const noexcept { return velocity_; }
    int health() const noexcept { return health_; }
    int maxHealth() const noexcept { return maxHealth_; }
    int shield() const noexcept { return shield_; }
    int maxShield() const noexcept { return maxShield_; }

    const WeaponState& weapon() const noexcept { return weapon_; }
    WeaponState& weapon() noexcept { return weapon_; }
    const SpecialState& special() const noexcept { return special_; }

    // --- Contribution statistics --------------------------------------------
    int shotsFired() const noexcept { return shotsFired_; }
    int damageDealt() const noexcept { return damageDealt_; }
    int damageTaken() const noexcept { return damageTaken_; }
    int pickupsCollected() const noexcept { return pickupsCollected_; }
    int scoreContribution() const noexcept { return scoreContribution_; }
    void addDamageDealt(int amount) noexcept {
        if (amount > 0) {
            damageDealt_ += amount;
        }
    }
    void addPickup() noexcept { ++pickupsCollected_; }
    void addScoreContribution(int points) noexcept {
        if (points > 0) {
            scoreContribution_ += points;
        }
    }

private:
    int index_ = 0;
    glm::vec2 position_{0.0f, 0.0f};
    glm::vec2 velocity_{0.0f, 0.0f};
    PlayerLifeState state_ = PlayerLifeState::Active;

    int health_ = 100;
    int maxHealth_ = 100;
    int shield_ = 0;
    int maxShield_ = 0;

    WeaponState weapon_{};
    SpecialState special_{};
    float overdriveFireRateMultiplier_ = 2.0f;
    float overdriveDamageMultiplier_ = 1.5f;

    float fireCooldown_ = 0.0f;
    float invulnerableTime_ = 0.0f;
    float respawnTimer_ = 0.0f;
    float muzzleFlashTime_ = 0.0f;

    int shotsFired_ = 0;
    int damageDealt_ = 0;
    int damageTaken_ = 0;
    int pickupsCollected_ = 0;
    int scoreContribution_ = 0;
};

}  // namespace cw::gameplay
