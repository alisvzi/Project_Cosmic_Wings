#pragma once

#include <array>
#include <cstdint>
#include <string>

#include <glm/glm.hpp>

namespace cw::gameplay {

/// Phase 6d-2C: optional Keldrax Sentry. It is an ordinary enemy archetype
/// (same pool, elite modifiers, score and drops) with an independently
/// rotating directional armour plate and an aimed three-shot burst.
enum class SentinelState {
    Entering = 0,
    Anchored,
    Patrolling,
    Aiming,
    Bursting,
    Venting,
    Withdrawing,
};

constexpr int kSentinelDefinitionId = 4;  // stable event reference (not an archetype)

const char* sentinelStateName(SentinelState state) noexcept;

/// Directional protection: attacks arriving inside `arcDegrees` around
/// `armorAngle` are reduced. Prism lances and the secondary effects of the
/// Cinder/Arc weapons have their own (higher) multipliers.
struct SentinelArmorConfig {
    float arcDegrees = 110.0f;
    float rotationSpeed = 42.0f;        // degrees/s while anchored or patrolling
    float protectedDamageMultiplier = 0.30f;
    float prismDamageMultiplier = 0.70f;
    float mortarSplashMultiplier = 0.80f;
    float arcChainMultiplier = 0.85f;
    float ventDuration = 1.00f;         // seconds of exposure after the burst
    int minimumDamage = 1;
    bool reflectProjectiles = false;
};

/// Aimed burst. All three shots use the position captured when charging
/// starts; co-op alternates targets. The cycle never shortens the telegraph
/// or the exposure window (elite fire rate reduces recovery only).
struct SentinelBurstConfig {
    int shotCount = 3;
    float shotSpacing = 0.16f;
    float cycleDuration = 3.20f;
    float telegraphDuration = 0.55f;
    float projectileSpeed = 6.125f;     // 245 design units/s / 40
    bool snapshotAim = true;
    bool alternateCoopTargets = true;
};

struct SentinelConfig {
    bool definitionEnabled = false;     // `sentinel.enabled`, authored definition gate
    std::string id = "sentinel";
    std::string nameKey = "ENEMY_SENTINEL";
    std::string assetId = "enemy_sentinel";
    int minChapter = 4;
    std::array<int, 11> excludedChapters{};  // chapter 5 is prohibited
    int baseHp = 125;
    int baseScore = 450;
    float radius = 0.625f;              // 25 design units
    float visualWidth = 1.80f;          // 72 design units
    float visualHeight = 1.70f;         // 68 design units
    float entrySpeed = 2.875f;          // 115 design units/s
    float patrolSpeed = 1.20f;          // 48 design units/s
    float patrolHalfWidth = 2.75f;      // 110 design units
    float coopHealthScale = 1.28f;
    float eliteChance = 0.12f;
    int eliteLimitPerWave = 1;
    int contactDamage = 1;              // hits use the normal enemy collision damage
    bool eliteEligible = true;
    bool salvageEligible = true;
    float randomDropChance = 0.10f;
    SentinelArmorConfig armor{};
    SentinelBurstConfig burst{};
    std::string stationaryFallbackId = "lancer";
    std::string patrolFallbackId = "weaver";

    /// True when the authored definition is enabled; the `features.sentinel`
    /// master switch is checked by the deployment director.
    bool active() const noexcept { return definitionEnabled; }
    bool chapterAllowed(int chapter) const noexcept {
        if (chapter < minChapter || chapter < 1 || chapter > 10) {
            return false;
        }
        for (int excluded : excludedChapters) {
            if (excluded == chapter) {
                return false;
            }
        }
        return true;
    }
};

/// Chapter HP multipliers from §4.3 (chapter 5 intentionally absent).
float sentinelChapterHealthMultiplier(int chapter) noexcept;

/// Maximum simultaneous Sentinels per chapter from §4.8.
int sentinelChapterLimit(int chapter) noexcept;

}  // namespace cw::gameplay
