#pragma once

#include "gameplay/Campaign.h"
#include "gameplay/Enemy.h"
#include "gameplay/Pickup.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <glm/glm.hpp>

namespace cw::gameplay {

/// Bonus encounter carried by local wave 9 of every chapter
/// (docs/HAZARDS_ENCOUNTERS_DESIGN.md §3). Evaluated once at wave entry.
enum class EncounterKind {
    None = 0,      // no encounter this wave (ordinary wave or encounters disabled)
    Courier = 1,   // Orivyn Relay: time-limited bonus target
    SupplyRun = 2, // Drift Cache: timed supply deliveries (fallback / Shatterveil)
};

/// Stable numeric reference used by courier events (`GameEvent::archetype`).
constexpr int kCourierDefinitionId = 1;
/// EnemyShot::archetype marker for courier defensive bolts (after the three
/// ordinary EnemyArchetype values), so the shot pool and presentation can tell
/// them apart from enemy eggs.
constexpr std::uint8_t kCourierShotArchetype = 3;

/// Courier path states (§3.4). The state is derived from the active elapsed
/// time so the 18 s deadline and the 3 s warning are exact.
enum class CourierState {
    Entering = 0,       // 0.0 - 1.5 s: descend from an upper corner
    Traverse = 1,       // 1.5 - 6.0 s: cross to the opposite side
    Return = 2,         // 6.0 - 10.5 s: reverse through a deeper curved path
    Evade = 3,          // 10.5 - 15.0 s: two shorter lateral arcs
    EscapeWarning = 4,  // 15.0 - 18.0 s: climb toward the exit, cargo lights flash
    Escaping = 5,       // after 18.0 s: leave through the upper boundary
    Resolved = 6,       // destroyed (hull separation presentation)
};

/// Authored per-chapter courier statistics (§3.3). Chapter 5 (Shatterveil) has
/// no entry: the courier is prohibited there.
struct CourierChapterStats {
    int chapter = 1;
    int health = 160;
    int score = 750;
    float pathSpeedMultiplier = 0.90f;
    float shotInterval = 3.2f;
    std::vector<EnemyArchetype> escorts;
};

/// The nine eligible chapters (1-4, 6-10) mirrored in gameplay.json.
std::vector<CourierChapterStats> defaultCourierChapters();

/// Courier tuning parsed from the `courier` section of gameplay.json. Lengths
/// and speeds use world units at the same 40 design px = 1 world unit scale as
/// hazards (TD-032): radius 21 px -> 0.525, visual 62x54 px -> 1.55x1.35,
/// travel 185 px/s -> 4.625, bolt 220 px/s -> 5.5.
struct CourierConfig {
    bool enabled = false;  // gameplay.json enables it; bare defaults stay encounter-free
    /// Phase 6b (Nova Salvage / Nova Bomb) is not implemented yet; when true a
    /// Nova Bomb launched during the chapter selects the Supply Run fallback.
    bool phase6bEnabled = false;
    float radius = 0.525f;
    float visualWidth = 1.55f;
    float visualHeight = 1.35f;
    float travelSpeed = 4.625f;
    float escapeDeadline = 18.0f;
    float exitDuration = 1.5f;
    float escapeWarning = 3.0f;
    float initialFireDelay = 2.0f;
    float shotSpeed = 5.5f;
    float aimTelegraph = 0.30f;
    float shotInterval = 3.0f;  // fallback when a chapter entry omits its own
    int shotDamage = 10;
    float coopHealthScale = 1.45f;
    float rewardWindow = 3.0f;
    float rewardCoreDelay = 0.65f;
    std::vector<CourierChapterStats> chapters = defaultCourierChapters();

    /// Authored entry for `chapter`, or nullptr when the courier is prohibited.
    const CourierChapterStats* statsForChapter(int chapter) const noexcept;
};

/// One timed supply delivery of the Drift Cache encounter (§3.8).
struct SupplyDelivery {
    float time = 0.0f;
    PickupType pickup = PickupType::StarCore;
};

/// Drift Cache fallback tuning parsed from the `supplyRun` section.
struct SupplyRunConfig {
    bool enabled = false;
    float duration = 14.0f;
    float hazardDensityMultiplier = 0.45f;
    int maxHazards = 10;
    bool allowBigAsteroids = false;
    bool allowRandomDrops = false;
    bool allowEnemies = false;
    float coopExtraCoreTime = 7.5f;
    std::vector<SupplyDelivery> deliveries = {
        {1.5f, PickupType::StarCore},
        {5.5f, PickupType::WeaponBeacon},
        {9.5f, PickupType::StarCore},
    };
};

const char* encounterKindName(EncounterKind kind) noexcept;
const char* courierStateName(CourierState state) noexcept;
bool parsePickupTypeName(std::string_view text, PickupType* out) noexcept;

/// Live Orivyn Relay state owned by GameSession (single instance, §3.3 max 1).
struct Courier {
    bool alive = false;       // entity still on the playfield (incl. escaping)
    bool resolved = false;    // outcome committed (destroyed or escaped)
    bool destroyed = false;   // resolved by destruction (false = escaped)
    bool targetable = false;  // can be damaged (after the entry pulse)
    CourierState state = CourierState::Entering;

    glm::vec2 position{0.0f, 0.0f};
    glm::vec2 velocity{0.0f, 0.0f};
    glm::vec2 entryPoint{0.0f, 0.0f};

    float radius = 0.525f;
    float visualWidth = 1.55f;
    float visualHeight = 1.35f;
    float elapsed = 0.0f;       // active seconds since spawn (drives states + deadline)
    float resolvedAge = 0.0f;   // seconds since the outcome was committed
    float rotation = 0.0f;      // radians, bank into horizontal motion
    float hitFlash = 0.0f;
    float contactCooldown = 0.0f;  // > 0: the current pass already hit a ship
    float fireCooldown = 0.0f;  // seconds until the next attack starts
    float aimTelegraph = 0.0f;  // > 0: muzzle charge in progress
    glm::vec2 aimTarget{0.0f, 0.0f};
    int aimTargetPlayer = -1;
    int lastTargetPlayer = -1;
    int entrySide = -1;  // -1: enters from upper-left, +1: from upper-right
    int chapter = 1;
    int health = 0;
    int maxHealth = 0;
    int scoreValue = 0;
    float escapeDeadline = 18.0f;
    float escapeWarning = 3.0f;
    float pathSpeedMultiplier = 1.0f;
    float shotInterval = 3.0f;
    float initialFireDelay = 2.0f;
    float shotSpeed = 5.5f;
    float aimTelegraphDuration = 0.30f;
    int shotDamage = 10;
    bool warned = false;
    bool escortsSpawned = false;
    bool rewardReleased = false;
};

}  // namespace cw::gameplay
