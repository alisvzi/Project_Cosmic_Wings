#pragma once

#include "gameplay/Weapon.h"

#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

namespace cw::gameplay {

/// Collectible drops (Phase 6). Star Core is the firepower upgrade (the
/// "Atomic Powerup" role); Weapon Beacon is the weapon switch / same-weapon
/// upgrade (the "Gift" role). See docs/WEAPONS_POWERUPS_DESIGN.md.
enum class PickupType {
    StarCore = 0,
    WeaponBeacon = 1,
};

/// Drop, fall and scoring tuning for pickups (`pickups` JSON section).
struct PickupTuning {
    float dropChance = 0.10f;     // chance per destroyed enemy while budget remains
    int maxDropsPerWave = 2;      // total power-ups a wave can drop
    float coreChance = 0.5f;      // share of drops that are Star Cores (max 1 per wave)
    float fallSpeed = 2.6f;       // world units / second
    float swayAmplitude = 0.9f;   // horizontal drift amplitude
    float swayFrequency = 1.3f;   // drift frequency (rad/s)
    float pickupRadius = 0.62f;   // collection radius
    float lifetime = 14.0f;       // seconds before a missed pickup despawns
    int coreScoreBase = 500;      // Star Core score = base + perLevel * new level
    int coreScorePerLevel = 100;
    int maxPowerBonus = 5000;     // "Full Power!" bonus, once per player per session
    int giftScore = 1000;         // fallback when a weapon definition omits giftScore
    int pickupPoolCapacity = 32;

    // Losing a ship: above `deathPenaltyHighThreshold` of max level the player
    // loses a flat `deathPenaltyHighLoss` levels; otherwise the level is halved.
    float deathPenaltyHighThreshold = 0.5f;
    int deathPenaltyHighLoss = 3;

    // Relief drops (CI "charity"): at wave start, a player whose power level
    // is below min(maxLevel, charityBaseLevel + charityPerWave * (wave - 1))
    // receives `charityBatch` owner-only Star Cores.
    int charityBaseLevel = 0;
    int charityPerWave = 1;
    int charityBatch = 6;
    float charityFallSpeed = 2.2f;
    float charitySpawnSpread = 12.0f;
    float charityStartHeight = 10.5f;
    float charityRowSpacing = 1.6f;

    std::uint32_t rngSeed = 0x9E3779B9u;
};

/// One falling pickup in the playfield.
struct Pickup {
    PickupType type = PickupType::StarCore;
    WeaponType weapon = WeaponType::PulseRepeater;  // payload of a WeaponBeacon
    glm::vec2 position{0.0f, 0.0f};
    float radius = 0.62f;
    float age = 0.0f;
    float lifetime = 14.0f;
    float fallSpeed = 2.6f;
    float swayAmplitude = 0.9f;
    float swayFrequency = 1.3f;
    float phase = 0.0f;
    int owner = -1;          // >= 0: collectible only by that player (relief drop)
    bool fromCharity = false;
    bool alive = false;
};

/// Fixed-capacity pickup pool (no allocations in the update path).
class PickupPool final {
public:
    PickupPool() = default;

    void initialize(std::uint32_t capacity);
    void clear() noexcept;

    /// Activates the first free slot with `prototype`; returns its index or -1.
    int spawn(const Pickup& prototype) noexcept;
    bool retire(std::uint32_t index) noexcept;

    /// Falls, sways and expires pickups; missed pickups despawn below the
    /// playfield or after their lifetime.
    void update(float dt, const glm::vec2& playfieldHalfExtents) noexcept;

    std::uint32_t activeCount() const noexcept { return activeCount_; }
    std::uint32_t capacity() const noexcept {
        return static_cast<std::uint32_t>(pickups_.size());
    }
    std::vector<Pickup>& pickups() noexcept { return pickups_; }
    const std::vector<Pickup>& pickups() const noexcept { return pickups_; }

private:
    std::vector<Pickup> pickups_;
    std::uint32_t activeCount_ = 0;
    std::uint32_t cursor_ = 0;
};

}  // namespace cw::gameplay
