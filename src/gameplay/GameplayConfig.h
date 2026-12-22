#pragma once

#include "gameplay/Courier.h"
#include "gameplay/Enemy.h"
#include "gameplay/Hazard.h"
#include "gameplay/Pickup.h"
#include "gameplay/Wave.h"
#include "gameplay/Weapon.h"

#include <filesystem>
#include <string>

#include <glm/glm.hpp>

namespace cw::gameplay {

/// Data-driven tuning for ships, weapons and projectiles. Loaded from
/// assets/data/gameplay.json when present; defaults keep the game playable
/// without any data files.
struct GameplayTuning {
    // Ship
    float playerSpeed = 11.0f;
    float playerRadius = 0.5f;
    float playfieldMargin = 0.9f;
    int playerMaxHealth = 100;
    int playerMaxShield = 50;
    glm::vec2 spawnP1{-3.5f, -6.0f};
    glm::vec2 spawnP2{3.5f, -6.0f};

    // Playfield (matches renderer::Camera2D 32x18 canonical playfield)
    glm::vec2 playfieldHalfExtents{16.0f, 9.0f};

    // Weapon (Phase 5 baseline; the weapon catalog below is authoritative for
    // per-weapon stats and power-level volleys).
    float baseFireInterval = 0.16f;
    float baseProjectileSpeed = 26.0f;
    float baseProjectileDamage = 10.0f;
    float projectileRadius = 0.22f;
    float projectileLifetime = 2.4f;
    int projectilePoolCapacity = 256;

    // Heat / overheat (Phase 6): per-shot heat comes from the weapon
    // definition; heat cools at this rate while not overheated, and a full bar
    // locks the weapon for overheatDuration seconds.
    float heatCoolPerSecond = 0.10f;
    float overheatDuration = 3.0f;

    // Special ability ("overdrive"): temporarily faster and stronger shots.
    float specialDuration = 3.0f;
    float specialCooldown = 8.0f;
    float overdriveFireRateMultiplier = 2.0f;
    float overdriveDamageMultiplier = 1.5f;

    // Enemies (Phase 5)
    int enemyPoolCapacity = 128;
    int enemyShotPoolCapacity = 128;
    int enemyCollisionDamage = 30;  // damage when an enemy rams a ship
};

/// Co-op session rules (see docs/MULTIPLAYER_DESIGN.md — Phase 3 defaults).
struct SessionRules {
    /// Shared pool of lives for the session; one life is consumed per
    /// destroyed ship. Single-player uses the same pool with one active ship.
    int sharedLives = 3;
    /// Delay before a destroyed ship respawns while a life remains.
    float respawnDelay = 2.0f;
    /// Invulnerability granted on respawn.
    float respawnInvulnerability = 1.5f;
    /// Short spawn protection at the start of a session.
    float initialInvulnerability = 1.5f;
    /// Keeps per-player contribution statistics (shots, damage, pickups)
    /// alongside the shared score.
    bool trackContributions = true;
};

/// Per-archetype enemy tuning (Phase 5).
struct EnemyTunings {
    EnemyTuning drone = defaultEnemyTuning(EnemyArchetype::Drone);
    EnemyTuning weaver = defaultEnemyTuning(EnemyArchetype::Weaver);
    EnemyTuning lancer = defaultEnemyTuning(EnemyArchetype::Lancer);
    EnemyTuning sentinel = defaultEnemyTuning(EnemyArchetype::Sentinel);

    const EnemyTuning& forArchetype(EnemyArchetype archetype) const noexcept {
        switch (archetype) {
            case EnemyArchetype::Drone:
                return drone;
            case EnemyArchetype::Weaver:
                return weaver;
            case EnemyArchetype::Lancer:
                return lancer;
            case EnemyArchetype::Sentinel:
                return sentinel;
        }
        return drone;
    }

    EnemyTuning& forArchetype(EnemyArchetype archetype) noexcept {
        switch (archetype) {
            case EnemyArchetype::Drone:
                return drone;
            case EnemyArchetype::Weaver:
                return weaver;
            case EnemyArchetype::Lancer:
                return lancer;
            case EnemyArchetype::Sentinel:
                return sentinel;
        }
        return drone;
    }
};

struct GameplayConfig {
    GameplayTuning tuning{};
    SessionRules rules{};
    EnemyTunings enemies{};
    WaveConfig wave = defaultWaveConfig();
    WeaponCatalog weapons = defaultWeaponCatalog();
    PickupTuning pickups{};
    /// Environmental asteroid hazards (Phase 6d-2). Disabled in bare defaults;
    /// assets/data/gameplay.json enables them with the ten-profile catalogue.
    HazardConfig hazards{};
    /// Bonus courier encounter and Drift Cache supply-run fallback carried by
    /// local wave 9 of every chapter (Phase 6d-2 §3). Disabled in bare defaults;
    /// assets/data/gameplay.json enables both.
    CourierConfig courier{};
    SupplyRunConfig supplyRun{};
    /// Optional Keldrax Sentry (Phase 6d-2C). `features.sentinel` is the master
    /// switch and the `sentinel` section holds the authored definition; both
    /// default to disabled so bare configs keep the original wave script.
    bool featuresSentinel = false;
    SentinelConfig sentinel{};

    static GameplayConfig defaults() noexcept { return GameplayConfig{}; }

    /// Loads tuning and rules from a JSON file. Missing keys keep defaults;
    /// malformed JSON or wrongly typed values fail and report through errorOut.
    static bool loadFromFile(const std::filesystem::path& path, GameplayConfig* out,
                             std::string* errorOut = nullptr);

    /// Parses the same JSON document from memory (used by tests and tools).
    static bool loadFromJson(const std::string& json, GameplayConfig* out,
                             std::string* errorOut = nullptr);
};

}  // namespace cw::gameplay
