#pragma once

#include "gameplay/Courier.h"
#include "gameplay/Enemy.h"
#include "gameplay/GameplayConfig.h"
#include "gameplay/Pickup.h"
#include "gameplay/Player.h"
#include "gameplay/ProjectilePool.h"
#include "gameplay/Wave.h"
#include "input/InputTypes.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace cw::gameplay {

enum class SessionState {
    Playing,
    GameOver,
};

/// Wave progression inside a session (Phase 5).
enum class WaveState {
    Spawning,      // formations are being released by the wave schedule
    Clearing,      // every formation has spawned; waiting for the playfield to empty
    Intermission,  // wave cleared: bonus awarded, next wave starts after clearDelay
};

/// Simulation events consumed by the presentation/audio layer.
enum class GameEventType {
    PlayerShot,
    EnemyShot,
    EnemyHit,
    EnemyDestroyed,
    PlayerHit,
    PlayerDestroyed,
    WaveStarted,
    WaveCompleted,
    GameOver,
    // Phase 6: weapons and pickups.
    PickupCollected,   // value = score awarded, archetype = PickupType
    WeaponChanged,     // value = WeaponType, archetype = new power level
    PowerUpgraded,     // value = new power level, archetype = WeaponType
    MaxPowerReached,   // value = bonus score, archetype = WeaponType
    PlayerOverheated,  // playerIndex, position
    ProjectileBurst,   // position, value = splash radius * 100, archetype = ShotVisual
    // Phase 6d-2: environmental hazards (asteroids).
    HazardHit,         // value = damage, archetype = HazardSize, temperature = HazardTemperature
    HazardDestroyed,   // value = score (0 for player contact), archetype = HazardSize
    // Phase 6d-2B: bonus courier encounter (archetype = kCourierDefinitionId).
    CourierSpawned,        // value = escape deadline in milliseconds
    CourierEscapeWarning,  // value = remaining milliseconds
    CourierDestroyed,      // value = awarded courier score
    CourierEscaped,        // value = 0
    // Phase 6d-2C: optional Keldrax Sentry (archetype = kSentinelDefinitionId).
    SentinelArmorBlocked,  // value = prevented damage
    SentinelBurstCharging, // value = telegraph duration in milliseconds
    SentinelArmorExposed,  // value = exposure duration in milliseconds
};

/// One event emitted by the session. `value` carries the score for
/// EnemyDestroyed, the damage for hit events, the wave number for WaveStarted
/// and the clear bonus for WaveCompleted; `archetype` is the EnemyArchetype
/// for enemy events (HazardSize for hazard events) and `temperature` is the
/// HazardTemperature for hazard events.
struct GameEvent {
    GameEventType type = GameEventType::PlayerShot;
    glm::vec2 position{0.0f, 0.0f};
    int playerIndex = -1;
    int value = 0;
    int archetype = 0;
    int temperature = 0;
};

/// Shared local co-op session: owns both player slots, the shared life pool,
/// the shared score, the projectile pool, the enemy/wave director and the
/// enemy projectile pool. One session serves single-player (one active slot)
/// and two-player co-op (both slots) with the same code.
class GameSession final {
public:
    static constexpr int kMaxPlayers = 2;
    static constexpr int kMaxFormations = 16;

    GameSession() = default;

    /// Starts a session with `playerCount` (1 or 2) active ships. `startWave`
    /// begins the endless loop at that wave number (1 by default; the
    /// `--start-wave` QA option uses it to jump straight to an encounter wave).
    void initialize(const GameplayConfig& config, int playerCount, int startWave = 1);
    /// Restarts the session with the same config and player count.
    void reset();

    /// Advances the simulation by `dt` seconds using resolved per-player
    /// intent. Inactive slots are ignored. Events emitted during the tick are
    /// appended to events(); the caller drains them with clearEvents().
    void update(float dt, const std::array<input::PlayerInput, kMaxPlayers>& inputs);

    /// Adds points to the shared score and optionally to one player's
    /// contribution statistics.
    void awardScore(int points, int playerIndex = -1) noexcept;

    /// Applies damage to one player's ship. A destroying hit consumes one
    /// shared life: the ship respawns after the respawn delay while lives
    /// remain, otherwise it stays defeated; when every active ship is defeated
    /// the session ends. Invulnerable ships ignore damage.
    void damagePlayer(int playerIndex, int amount) noexcept;

    const GameplayConfig& config() const noexcept { return config_; }
    int playerCount() const noexcept { return playerCount_; }
    int lives() const noexcept { return lives_; }
    int score() const noexcept { return score_; }
    SessionState state() const noexcept { return state_; }
    bool isGameOver() const noexcept { return state_ == SessionState::GameOver; }
    std::uint32_t tickCount() const noexcept { return tickCount_; }

    /// Current wave number (starts at 1 and increments after each clear).
    int wave() const noexcept { return wave_; }
    WaveState waveState() const noexcept { return waveState_; }
    /// Seconds left until the next wave starts while in Intermission.
    float intermissionRemaining() const noexcept { return intermissionTimer_; }
    /// Alive enemies on the playfield.
    std::uint32_t enemiesRemaining() const noexcept { return enemies_.activeCount(); }
    /// Formations still waiting for their scheduled spawn time in this wave.
    int pendingFormations() const noexcept;

    const Player& player(int index) const noexcept;
    Player& player(int index) noexcept;

    const ProjectilePool& projectiles() const noexcept { return projectiles_; }
    ProjectilePool& projectiles() noexcept { return projectiles_; }

    const EnemyPool& enemies() const noexcept { return enemies_; }
    EnemyPool& enemies() noexcept { return enemies_; }
    const EnemyShotPool& enemyShots() const noexcept { return enemyShots_; }
    EnemyShotPool& enemyShots() noexcept { return enemyShots_; }

    const PickupPool& pickups() const noexcept { return pickups_; }
    PickupPool& pickups() noexcept { return pickups_; }

    /// Environmental asteroid hazards on the playfield (Phase 6d-2).
    const HazardPool& hazards() const noexcept { return hazards_; }
    HazardPool& hazards() noexcept { return hazards_; }
    /// Profile selected for the current wave (chapter progression).
    const HazardProfile& hazardProfile() const noexcept {
        return config_.hazards.profileForWave(wave_);
    }

    /// Bonus encounter running on this wave (Phase 6d-2B): Courier (Orivyn
    /// Relay) or SupplyRun (Drift Cache), chosen once at local wave 9 entry.
    const Courier& courier() const noexcept { return courier_; }
    EncounterKind encounterKind() const noexcept { return encounterKind_; }
    bool encounterActive() const noexcept {
        return encounterKind_ != EncounterKind::None && !encounterResolved_;
    }
    int encounterChapter() const noexcept { return encounterChapter_; }
    /// Seconds the Drift Cache has been active (0 when no supply run is running).
    float supplyRunTime() const noexcept { return supplyRunTime_; }
    /// Seconds left in the Drift Cache supply interval (0 when inactive).
    float supplyRunRemaining() const noexcept {
        return encounterKind_ == EncounterKind::SupplyRun && !encounterResolved_
                   ? std::max(0.0f, config_.supplyRun.duration - supplyRunTime_)
                   : 0.0f;
    }
    /// Phase 6b hook: records a Nova Bomb launch in the current chapter. With
    /// `courier.phase6bEnabled` that turns local wave 9 into a Supply Run.
    void notifyNovaBombLaunched() noexcept { bombLaunchedThisChapter_ = true; }

    /// Events emitted since the last clearEvents() call.
    const std::vector<GameEvent>& events() const noexcept { return events_; }
    void clearEvents() noexcept { events_.clear(); }

    /// Spawn position for a player slot.
    glm::vec2 spawnFor(int index) const noexcept;

private:
    struct FormationRuntime {
        FormationSpec spec{};
        glm::vec2 anchor{0.0f, 0.0f};
        float elapsed = 0.0f;
        int aliveCount = 0;
        bool active = false;
    };

    void updatePlayer(int index, const input::PlayerInput& intent, float dt);
    bool allPlayersDefeated() const noexcept;

    void updateWave(float dt);
    void spawnFormation(const FormationSpec& spec);
    void updateEnemies(float dt);
    void updateEnemyShots(float dt);
    void resolveCollisions();
    void checkWaveCleared();
    void removeEnemy(std::uint32_t index);
    void fireEnemyWeapons(const Enemy& enemy, const EnemyTuning& tuning);
    int nearestActivePlayer(const glm::vec2& from) const noexcept;

    // --- Phase 6: weapons, pickups, drops -----------------------------------
    void firePlayerVolley(int index, const Player& ship);
    void updatePickups(float dt);
    void applyPickup(int playerIndex, const Pickup& pickup);
    void spawnCharityForWave();
    void resetWaveDropBudget() noexcept;
    void tryDropPickup(const glm::vec2& position, bool allowDrop = true);
    /// Damage paths: 0 = direct hit, 1 = splash, 2 = chained secondary hit.
    /// The origin and weapon visual drive the Sentinel's armour multipliers.
    void applyEnemyDamage(std::uint32_t enemyIndex, int damage, int owner,
                          const glm::vec2& damageOrigin, ShotVisual visual, int damagePath);
    void applySplash(const glm::vec2& center, float radius, int damage, int owner,
                     Projectile& shot);
    void applyChain(const glm::vec2& center, int count, float range, int damage, int owner,
                    Projectile& shot);
    bool isMarked(const Projectile& shot, std::uint32_t enemyIndex) const noexcept;
    void markHit(Projectile& shot, std::uint32_t enemyIndex) noexcept;
    float nextRandom() noexcept;
    WeaponType randomWeapon() noexcept;

    // --- Phase 6d-2: environmental hazards (asteroids) ----------------------
    void updateHazards(float dt);
    void spawnHazardRoot(const HazardProfile& profile, bool allowBig = true,
                         std::uint32_t maxActive = 48);
    Hazard makeHazard(HazardSize size, HazardTemperature temperature, const HazardProfile& profile,
                      const glm::vec2& position, float speed, float angleDeg);
    HazardSize sampleHazardSize(const HazardProfile& profile) noexcept;
    HazardTemperature sampleHazardTemperature(const HazardProfile& profile) noexcept;
    void applyHazardDamage(std::uint32_t hazardIndex, int damage, int owner,
                           Projectile* shot = nullptr);
    void splitHazard(const Hazard& parent, Projectile* shot);
    bool isMarkedHazard(const Projectile& shot, std::uint32_t hazardIndex) const noexcept;
    void markHazardHit(Projectile& shot, std::uint32_t hazardIndex) noexcept;

    // --- Phase 6d-2B: bonus courier and Drift Cache supply run --------------
    struct PendingReward {
        Pickup pickup{};
        float delay = 0.0f;
        bool active = false;
    };

    void beginEncounterForWave();
    void spawnCourier();
    void updateCourier(float dt);
    glm::vec2 courierTarget() const noexcept;
    void spawnCourierEscorts();
    void updateEscortEnemy(Enemy& enemy, const EnemyTuning& tuning, float dt);
    void startCourierTelegraph();
    void fireCourierShot();
    void resolveCourierDeadline();
    void applyCourierDamage(int damage, int owner);
    void resolveCourierDestroyed(int owner);
    void resolveCourierEscaped();
    void retireEscortsAndShots();
    void spawnCourierRewards(const glm::vec2& position);
    void updateSupplyRun(float dt);
    void updatePendingRewards(float dt);
    void spawnSupplyPickup(PickupType type, int deliveryIndex);
    Pickup makeRewardPickup(PickupType type, const glm::vec2& position);

    // --- Phase 6d-2C: optional Keldrax Sentry -------------------------------
    void deploySentinels();
    void spawnSentinelFallback(bool patrol);
    void updateSentinel(Enemy& enemy, float dt);
    void updateSentinelAttack(Enemy& enemy, float dt);
    void fireSentinelShot(Enemy& enemy);
    int chooseSentinelTarget(const Enemy& enemy) const noexcept;
    bool sentinelArcCovers(const Enemy& enemy, const glm::vec2& origin) const noexcept;
    float sentinelDamageMultiplier(ShotVisual visual, int damagePath,
                                   bool blocked) const noexcept;
    bool sentinelShotSlotsAvailable() const noexcept;

    GameplayConfig config_{};
    std::array<Player, kMaxPlayers> players_{};
    ProjectilePool projectiles_{};
    EnemyPool enemies_{};
    EnemyShotPool enemyShots_{};
    PickupPool pickups_{};
    HazardPool hazards_{};
    std::array<FormationRuntime, kMaxFormations> formations_{};
    std::vector<GameEvent> events_;

    int playerCount_ = 1;
    int lives_ = 0;
    int score_ = 0;
    SessionState state_ = SessionState::Playing;
    std::uint32_t tickCount_ = 0;

    int wave_ = 1;
    float waveTime_ = 0.0f;
    std::size_t nextFormation_ = 0;
    WaveState waveState_ = WaveState::Spawning;
    float intermissionTimer_ = 0.0f;

    std::uint32_t rngState_ = 0x9E3779B9u;
    int waveDropsRemaining_ = 0;
    bool waveCoreDropped_ = false;
    std::array<bool, kMaxPlayers> maxPowerAwarded_{};

    // Hazard director state (Phase 6d-2).
    float hazardSpawnAccumulator_ = 0.0f;
    float hazardAlternateTimer_ = 4.0f;
    int hazardAlternateSign_ = 1;

    // Bonus encounter state (Phase 6d-2B).
    Courier courier_{};
    EncounterKind encounterKind_ = EncounterKind::None;
    bool encounterResolved_ = true;
    int encounterChapter_ = 1;
    int lastChapter_ = 1;
    bool bombLaunchedThisChapter_ = false;
    float supplyRunTime_ = 0.0f;
    std::uint32_t supplyDeliveredMask_ = 0;
    int startWave_ = 1;
    std::array<PendingReward, 4> pendingRewards_{};

    // Sentinel deployment state (Phase 6d-2C), reset at each wave start.
    int sentinelEliteCount_ = 0;
};

}  // namespace cw::gameplay
