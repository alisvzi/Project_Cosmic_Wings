#include "gameplay/GameSession.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace cw::gameplay {
namespace {

// Delivered Raptor art (drawn on a 2.0-unit quad): the nose tip sits ~0.92
// units above the hull centre, so player bolts leave from the nose instead of
// the cockpit. Per-shot `y` offsets from the weapon table still add on top.
constexpr float kPlayerNoseOffset = 0.92f;

// Enemy muzzle offsets from the hull centre (world units, art faces down) at
// the drawn quad sizes: Drone 1.30, Weaver 1.55, Lancer 2.00. The Drone and
// Weaver have one centreline launcher at the bottom; the Lancer has three
// muzzles (left shoulder, belly, right shoulder) matching its 3-egg spread.
constexpr glm::vec2 kDroneMuzzle{0.0f, -0.48f};
constexpr glm::vec2 kWeaverMuzzle{0.0f, -0.65f};
constexpr glm::vec2 kLancerBellyMuzzle{0.0f, -0.75f};
constexpr glm::vec2 kLancerLeftMuzzle{-0.75f, -0.44f};
constexpr glm::vec2 kLancerRightMuzzle{0.75f, -0.44f};

}  // namespace

void GameSession::initialize(const GameplayConfig& config, int playerCount, int startWave) {
    config_ = config;
    playerCount_ = std::clamp(playerCount, 1, kMaxPlayers);
    startWave_ = std::max(1, startWave);
    projectiles_.initialize(static_cast<std::uint32_t>(config_.tuning.projectilePoolCapacity));
    enemies_.initialize(static_cast<std::uint32_t>(config_.tuning.enemyPoolCapacity));
    enemyShots_.initialize(static_cast<std::uint32_t>(config_.tuning.enemyShotPoolCapacity));
    pickups_.initialize(static_cast<std::uint32_t>(config_.pickups.pickupPoolCapacity));
    hazards_.initialize(static_cast<std::uint32_t>(std::max(1, config_.hazards.poolCapacity)));
    reset();
}

void GameSession::reset() {
    lives_ = config_.rules.sharedLives;
    score_ = 0;
    state_ = SessionState::Playing;
    tickCount_ = 0;
    projectiles_.clear();
    enemies_.clear();
    enemyShots_.clear();
    pickups_.clear();
    hazards_.clear();
    courier_ = Courier{};
    encounterKind_ = EncounterKind::None;
    encounterResolved_ = true;
    encounterChapter_ = campaignChapterForWave(startWave_);
    lastChapter_ = encounterChapter_;
    bombLaunchedThisChapter_ = false;
    supplyRunTime_ = 0.0f;
    supplyDeliveredMask_ = 0;
    sentinelEliteCount_ = 0;
    for (PendingReward& reward : pendingRewards_) {
        reward = PendingReward{};
    }
    hazardSpawnAccumulator_ = 0.0f;
    hazardAlternateTimer_ = 4.0f;
    hazardAlternateSign_ = 1;
    rngState_ = config_.pickups.rngSeed != 0 ? config_.pickups.rngSeed : 0x9E3779B9u;
    maxPowerAwarded_.fill(false);
    resetWaveDropBudget();
    for (FormationRuntime& formation : formations_) {
        formation = FormationRuntime{};
    }
    events_.clear();

    wave_ = startWave_;
    waveTime_ = 0.0f;
    nextFormation_ = 0;
    waveState_ = WaveState::Spawning;
    intermissionTimer_ = 0.0f;

    for (int index = 0; index < kMaxPlayers; ++index) {
        if (index < playerCount_) {
            players_[static_cast<std::size_t>(index)].reset(
                index, config_, spawnFor(index), config_.rules.initialInvulnerability);
        } else {
            players_[static_cast<std::size_t>(index)].markDefeated();
        }
    }

    events_.push_back({GameEventType::WaveStarted, {0.0f, 0.0f}, -1, wave_, 0});
    beginEncounterForWave();
    spawnCharityForWave();
    deploySentinels();
}

void GameSession::resetWaveDropBudget() noexcept {
    waveDropsRemaining_ = config_.pickups.maxDropsPerWave;
    waveCoreDropped_ = false;
}

glm::vec2 GameSession::spawnFor(int index) const noexcept {
    return index == 0 ? config_.tuning.spawnP1 : config_.tuning.spawnP2;
}

const Player& GameSession::player(int index) const noexcept {
    return players_[static_cast<std::size_t>(
        index >= 0 && index < kMaxPlayers ? index : 0)];
}

Player& GameSession::player(int index) noexcept {
    return players_[static_cast<std::size_t>(
        index >= 0 && index < kMaxPlayers ? index : 0)];
}

int GameSession::pendingFormations() const noexcept {
    if (encounterKind_ == EncounterKind::SupplyRun && !encounterResolved_) {
        return 0;  // Drift Cache waves replace ordinary formations
    }
    const std::size_t total = config_.wave.formations.size();
    return nextFormation_ >= total ? 0 : static_cast<int>(total - nextFormation_);
}

void GameSession::awardScore(int points, int playerIndex) noexcept {
    if (points <= 0) {
        return;
    }
    score_ += points;
    if (config_.rules.trackContributions && playerIndex >= 0 && playerIndex < playerCount_) {
        players_[static_cast<std::size_t>(playerIndex)].addScoreContribution(points);
    }
}

bool GameSession::allPlayersDefeated() const noexcept {
    for (int index = 0; index < playerCount_; ++index) {
        if (players_[static_cast<std::size_t>(index)].state() != PlayerLifeState::Defeated) {
            return false;
        }
    }
    return true;
}

void GameSession::damagePlayer(int playerIndex, int amount) noexcept {
    if (state_ != SessionState::Playing || playerIndex < 0 || playerIndex >= playerCount_ ||
        amount <= 0) {
        return;
    }
    Player& ship = players_[static_cast<std::size_t>(playerIndex)];
    if (!ship.isAlive() || ship.isInvulnerable()) {
        return;
    }
    const glm::vec2 hitPosition = ship.position();
    const bool destroyed = ship.takeDamage(amount);
    events_.push_back(
        {GameEventType::PlayerHit, hitPosition, playerIndex, amount, 0});
    if (!destroyed) {
        return;
    }

    // The ship was destroyed: firepower is penalised (weapon kept), then one
    // shared life is consumed.
    const WeaponDef& weaponDef = config_.weapons.forType(ship.weapon().type);
    ship.applyDeathPenalty(weaponDef, config_.weapons.maxLevel,
                           config_.pickups.deathPenaltyHighThreshold,
                           config_.pickups.deathPenaltyHighLoss);
    if (lives_ > 0) {
        --lives_;
    }
    if (lives_ > 0) {
        ship.beginRespawn(config_.rules.respawnDelay);
    } else {
        ship.markDefeated();
    }
    events_.push_back({GameEventType::PlayerDestroyed, hitPosition, playerIndex, 0, 0});

    if (allPlayersDefeated()) {
        state_ = SessionState::GameOver;
        events_.push_back({GameEventType::GameOver, hitPosition, playerIndex, 0, 0});
    }
}

void GameSession::updatePlayer(int index, const input::PlayerInput& intent, float dt) {
    Player& ship = players_[static_cast<std::size_t>(index)];

    if (ship.state() == PlayerLifeState::Defeated) {
        return;
    }

    ship.tick(dt);

    if (ship.state() == PlayerLifeState::Respawning) {
        if (ship.isRespawnDue()) {
            ship.respawn(spawnFor(index), config_.rules.respawnInvulnerability);
        }
        return;
    }

    ship.applyMovement(intent.move, dt, config_.tuning);

    if (intent.specialPressed || (intent.special && ship.canActivateSpecial())) {
        ship.tryActivateSpecial();
    }

    if (intent.fire && ship.canFire()) {
        const bool overheatedNow = ship.consumeFire();
        firePlayerVolley(index, ship);
        if (overheatedNow) {
            events_.push_back({GameEventType::PlayerOverheated, ship.position(), index, 0, 0});
        }
    }
}

void GameSession::firePlayerVolley(int index, const Player& ship) {
    const WeaponDef& def = config_.weapons.forType(ship.weapon().type);
    const WeaponLevel& level = def.level(ship.weapon().level);
    const glm::vec2 muzzleBase = ship.position() + glm::vec2(0.0f, kPlayerNoseOffset);
    for (const ShotSpec& spec : level.shots) {
        const float angle = spec.angleDeg * 0.017453292519943295f;
        const glm::vec2 direction{std::sin(angle), std::cos(angle)};
        Projectile shot;
        shot.position = muzzleBase + glm::vec2(spec.offsetX, spec.offsetY);
        shot.velocity = direction * (def.projectileSpeed * spec.speedScale);
        shot.radius = def.projectileRadius * spec.radiusScale;
        shot.lifetime = def.projectileLifetime;
        shot.damage = std::max(1, static_cast<int>(std::lround(ship.currentDamage() *
                                                               spec.damageScale)));
        shot.owner = index;
        shot.pierce = std::max(1, spec.pierce);
        shot.splashRadius = spec.splashRadius;
        shot.splashDamageScale =
            spec.splashDamageScale > 0.0f ? spec.splashDamageScale : def.splashDamageScale;
        shot.chainCount = spec.chainCount;
        shot.chainRange = spec.chainRange;
        shot.chainDamageScale =
            spec.chainDamageScale > 0.0f ? spec.chainDamageScale : def.chainDamageScale;
        shot.visual = static_cast<int>(spec.visual);
        if (projectiles_.spawn(shot)) {
            events_.push_back(
                {GameEventType::PlayerShot, shot.position, index, shot.damage, 0});
        }
    }
}

// --- Wave director -----------------------------------------------------------

void GameSession::updateWave(float dt) {
    if (waveState_ == WaveState::Spawning) {
        if (encounterKind_ == EncounterKind::SupplyRun) {
            // Drift Cache: no ordinary alien formations are required this wave.
            nextFormation_ = config_.wave.formations.size();
            waveState_ = WaveState::Clearing;
            return;
        }
        waveTime_ += dt;
        const auto& specs = config_.wave.formations;
        while (nextFormation_ < specs.size() && specs[nextFormation_].time <= waveTime_) {
            spawnFormation(specs[nextFormation_]);
            ++nextFormation_;
        }
        if (nextFormation_ >= specs.size()) {
            waveState_ = WaveState::Clearing;
        }
    } else if (waveState_ == WaveState::Intermission) {
        intermissionTimer_ -= dt;
        if (intermissionTimer_ <= 0.0f) {
            intermissionTimer_ = 0.0f;
            ++wave_;
            waveTime_ = 0.0f;
            nextFormation_ = 0;
            waveState_ = WaveState::Spawning;
            hazardSpawnAccumulator_ = 0.0f;
            hazardAlternateTimer_ = 4.0f;
            hazardAlternateSign_ = 1;
            resetWaveDropBudget();
            events_.push_back({GameEventType::WaveStarted, {0.0f, 0.0f}, -1, wave_, 0});
            beginEncounterForWave();
            spawnCharityForWave();
            deploySentinels();
        }
    }
}

void GameSession::spawnFormation(const FormationSpec& spec) {
    int formationSlot = -1;
    for (int i = 0; i < kMaxFormations; ++i) {
        if (!formations_[static_cast<std::size_t>(i)].active) {
            formationSlot = i;
            break;
        }
    }
    if (formationSlot < 0) {
        return;  // no free formation slot; drop this formation safely
    }

    FormationRuntime& formation = formations_[static_cast<std::size_t>(formationSlot)];
    formation = FormationRuntime{};
    formation.spec = spec;
    formation.anchor = spec.origin;
    formation.active = true;

    const EnemyTuning& tuning = config_.enemies.forArchetype(spec.archetype);
    const std::vector<glm::vec2> offsets = formationOffsets(spec.shape, spec.count, spec.spacing);
    const float healthScale =
        1.0f + config_.wave.healthScalePerWave * static_cast<float>(wave_ - 1);
    const int scaledHealth = std::max(
        1, static_cast<int>(std::lround(static_cast<float>(tuning.health) * healthScale)));

    for (std::size_t i = 0; i < offsets.size(); ++i) {
        Enemy enemy;
        enemy.archetype = spec.archetype;
        enemy.slotOffset = offsets[i];
        enemy.position = formation.anchor + enemy.slotOffset;
        enemy.radius = tuning.radius;
        enemy.fireInterval = tuning.fireInterval;
        enemy.fireCooldown = tuning.fireInterval * (0.45f + 0.12f * static_cast<float>(i % 5));
        enemy.maxHealth = scaledHealth;
        enemy.health = scaledHealth;
        enemy.scoreValue = tuning.score;
        enemy.formationSlot = formationSlot;
        enemy.slot = static_cast<int>(i);
        enemy.alive = true;
        if (enemies_.spawn(enemy) >= 0) {
            ++formation.aliveCount;
        }
    }
    if (formation.aliveCount == 0) {
        formation.active = false;
    }
}

void GameSession::removeEnemy(std::uint32_t index) {
    if (index >= enemies_.enemies().size()) {
        return;
    }
    Enemy& enemy = enemies_.enemies()[index];
    if (!enemy.alive) {
        return;
    }
    const int formationSlot = enemy.formationSlot;
    enemies_.retire(index);
    if (formationSlot >= 0 && formationSlot < kMaxFormations) {
        FormationRuntime& formation = formations_[static_cast<std::size_t>(formationSlot)];
        if (formation.active) {
            formation.aliveCount = std::max(0, formation.aliveCount - 1);
            if (formation.aliveCount == 0) {
                formation.active = false;
            }
        }
    }
}

int GameSession::nearestActivePlayer(const glm::vec2& from) const noexcept {
    int best = -1;
    float bestDistanceSq = std::numeric_limits<float>::max();
    for (int i = 0; i < playerCount_; ++i) {
        const Player& ship = players_[static_cast<std::size_t>(i)];
        if (!ship.isAlive()) {
            continue;
        }
        const glm::vec2 delta = ship.position() - from;
        const float distanceSq = glm::dot(delta, delta);
        if (distanceSq < bestDistanceSq) {
            bestDistanceSq = distanceSq;
            best = i;
        }
    }
    return best;
}

void GameSession::fireEnemyWeapons(const Enemy& enemy, const EnemyTuning& tuning) {
    const int target = nearestActivePlayer(enemy.position);
    auto spawnShot = [&](const glm::vec2& muzzleOffset, const glm::vec2& direction) {
        EnemyShot shot;
        shot.position = enemy.position + muzzleOffset;
        shot.velocity = direction * tuning.projectileSpeed;
        shot.radius = 0.26f;
        shot.lifetime = 6.0f;
        shot.damage = tuning.projectileDamage;
        shot.archetype = static_cast<std::uint8_t>(enemy.archetype);
        if (enemyShots_.spawn(shot)) {
            events_.push_back({GameEventType::EnemyShot, enemy.position, target, 0,
                               static_cast<int>(enemy.archetype)});
        }
    };

    glm::vec2 aim{0.0f, -1.0f};
    if (target >= 0) {
        const glm::vec2 toTarget = players_[static_cast<std::size_t>(target)].position() -
                                   enemy.position;
        const float length = glm::length(toTarget);
        if (length > 1.0e-3f) {
            aim = toTarget / length;
        }
    }

    switch (enemy.archetype) {
        case EnemyArchetype::Drone:
            // Straight drop from the bottom-centre launcher: predictable, easy to dodge.
            spawnShot(kDroneMuzzle, {0.0f, -1.0f});
            break;
        case EnemyArchetype::Weaver:
            // Single aimed shot from the bottom-centre launcher at the nearest active ship.
            spawnShot(kWeaverMuzzle, aim);
            break;
        case EnemyArchetype::Lancer: {
            // Three-way spread from the three muzzles: left shoulder, belly, right shoulder.
            const float baseAngle = std::atan2(aim.y, aim.x);
            constexpr float kSpread = 0.26f;
            for (int k = -1; k <= 1; ++k) {
                const float angle = baseAngle + static_cast<float>(k) * kSpread;
                const glm::vec2 muzzle = k < 0   ? kLancerLeftMuzzle
                                         : k > 0 ? kLancerRightMuzzle
                                                 : kLancerBellyMuzzle;
                spawnShot(muzzle, {std::cos(angle), std::sin(angle)});
            }
            break;
        }
        case EnemyArchetype::Sentinel:
            // The Sentry's aimed three-shot burst is driven by updateSentinelAttack.
            break;
    }
}

void GameSession::updateEnemies(float dt) {
    const glm::vec2 half = config_.tuning.playfieldHalfExtents;

    // Advance formation anchors: every formation descends at its archetype
    // speed while drifting horizontally with its configured sway.
    for (FormationRuntime& formation : formations_) {
        if (!formation.active) {
            continue;
        }
        formation.elapsed += dt;
        const EnemyTuning& tuning = config_.enemies.forArchetype(formation.spec.archetype);
        const float sway = std::sin(formation.elapsed * formation.spec.swayFrequency) *
                           formation.spec.swayAmplitude;
        formation.anchor = {formation.spec.origin.x + sway,
                            formation.spec.origin.y - tuning.speed * formation.elapsed};
    }

    for (std::uint32_t index = 0; index < enemies_.enemies().size(); ++index) {
        Enemy& enemy = enemies_.enemies()[index];
        if (!enemy.alive) {
            continue;
        }
        const EnemyTuning& tuning = config_.enemies.forArchetype(enemy.archetype);
        if (enemy.archetype == EnemyArchetype::Sentinel) {
            updateSentinel(enemy, dt);
            continue;
        }
        if (enemy.escort) {
            // Courier escorts (Phase 6d-2B): follow the courier during entry and
            // the first traverse, then break into ordinary attack movement.
            enemy.age += dt;
            if (enemy.hitFlash > 0.0f) {
                enemy.hitFlash = std::max(0.0f, enemy.hitFlash - dt);
            }
            updateEscortEnemy(enemy, tuning, dt);
            if (enemy.position.y < -half.y - 1.4f) {
                removeEnemy(index);
                continue;
            }
            enemy.fireCooldown -= dt;
            if (enemy.fireCooldown <= 0.0f && enemy.position.y < half.y + 0.6f &&
                enemy.position.y > -half.y + 1.0f) {
                enemy.fireCooldown = enemy.fireInterval;
                fireEnemyWeapons(enemy, tuning);
            }
            continue;
        }
        const FormationRuntime& formation =
            formations_[static_cast<std::size_t>(std::max(0, enemy.formationSlot))];

        glm::vec2 target = formation.anchor + enemy.slotOffset;
        if (enemy.archetype == EnemyArchetype::Weaver) {
            // Individual weave so the line ripples instead of sliding rigidly.
            target.x += std::sin(formation.elapsed * tuning.swayFrequency * 1.7f +
                                 static_cast<float>(enemy.slot) * 0.9f) *
                        0.85f;
        }
        enemy.velocity = dt > 0.0f ? (target - enemy.position) / dt : glm::vec2{0.0f, 0.0f};
        enemy.position = target;
        enemy.age += dt;
        if (enemy.hitFlash > 0.0f) {
            enemy.hitFlash = std::max(0.0f, enemy.hitFlash - dt);
        }

        // Enemies that slip past the bottom edge leave without scoring.
        if (enemy.position.y < -half.y - 1.4f) {
            removeEnemy(index);
            continue;
        }

        // Fire only once inside the visible playfield.
        enemy.fireCooldown -= dt;
        if (enemy.fireCooldown <= 0.0f && enemy.position.y < half.y + 0.6f &&
            enemy.position.y > -half.y + 1.0f) {
            enemy.fireCooldown = enemy.fireInterval;
            fireEnemyWeapons(enemy, tuning);
        }
    }
}

void GameSession::updateEnemyShots(float dt) {
    enemyShots_.update(dt, config_.tuning.playfieldHalfExtents);
}

// --- Collisions and destruction ----------------------------------------------

void GameSession::resolveCollisions() {
    // 1. Player projectiles vs enemies (pierce / splash / chain aware).
    for (std::uint32_t p = 0; p < projectiles_.projectiles().size(); ++p) {
        Projectile& shot = projectiles_.projectiles()[p];
        if (!shot.alive) {
            continue;
        }
        for (std::uint32_t e = 0; e < enemies_.enemies().size(); ++e) {
            if (!shot.alive) {
                break;
            }
            const Enemy& enemy = enemies_.enemies()[e];
            if (!enemy.alive || isMarked(shot, e)) {
                continue;
            }
            const float reach = shot.radius + enemy.radius;
            const glm::vec2 delta = enemy.position - shot.position;
            if (glm::dot(delta, delta) > reach * reach) {
                continue;
            }

            const int damage = shot.damage;
            const int owner = shot.owner;
            const glm::vec2 impact = enemy.position;
            markHit(shot, e);
            applyEnemyDamage(e, damage, owner, shot.position,
                             static_cast<ShotVisual>(shot.visual), 0);

            if (shot.splashRadius > 0.0f) {
                const int splashDamage =
                    std::max(1, static_cast<int>(std::lround(damage * shot.splashDamageScale)));
                applySplash(impact, shot.splashRadius, splashDamage, owner, shot);
                events_.push_back({GameEventType::ProjectileBurst, impact, owner,
                                   static_cast<int>(std::lround(shot.splashRadius * 100.0f)),
                                   shot.visual});
            }
            if (shot.chainCount > 0) {
                const int chainDamage =
                    std::max(1, static_cast<int>(std::lround(damage * shot.chainDamageScale)));
                applyChain(impact, shot.chainCount, shot.chainRange, chainDamage, owner, shot);
            }
            if (shot.pierce <= 1) {
                projectiles_.retire(p);
                break;
            }
            --shot.pierce;
        }
        if (!shot.alive) {
            continue;
        }
        // 1b. Player projectiles vs environmental hazards: same traits apply
        // (pierce continues through, splash and chain include rocks, and one
        // shot never damages the same rock twice). Children created by a split
        // during this resolution are marked so they are not hit recursively.
        for (std::uint32_t h = 0; h < hazards_.hazards().size(); ++h) {
            if (!shot.alive) {
                break;
            }
            const Hazard& hazard = hazards_.hazards()[h];
            if (!hazard.alive || isMarkedHazard(shot, h)) {
                continue;
            }
            const float reach = shot.radius + hazard.radius;
            const glm::vec2 delta = hazard.position - shot.position;
            if (glm::dot(delta, delta) > reach * reach) {
                continue;
            }
            const int damage = shot.damage;
            const int owner = shot.owner;
            const glm::vec2 impact = hazard.position;
            markHazardHit(shot, h);
            applyHazardDamage(h, damage, owner, &shot);
            if (shot.splashRadius > 0.0f) {
                const int splashDamage =
                    std::max(1, static_cast<int>(std::lround(damage * shot.splashDamageScale)));
                applySplash(impact, shot.splashRadius, splashDamage, owner, shot);
                events_.push_back({GameEventType::ProjectileBurst, impact, owner,
                                   static_cast<int>(std::lround(shot.splashRadius * 100.0f)),
                                   shot.visual});
            }
            if (shot.chainCount > 0) {
                const int chainDamage =
                    std::max(1, static_cast<int>(std::lround(damage * shot.chainDamageScale)));
                applyChain(impact, shot.chainCount, shot.chainRange, chainDamage, owner, shot);
            }
            if (shot.pierce <= 1) {
                projectiles_.retire(p);
                break;
            }
            --shot.pierce;
        }
        if (!shot.alive) {
            continue;
        }
        // 1c. Player projectiles vs the bonus courier (Phase 6d-2B): same shot
        // traits apply (pierce continues past it, splash and chain include it,
        // one shot hits it once). The courier only takes damage while
        // targetable and before its outcome is committed.
        if (courier_.alive && courier_.targetable && !courier_.resolved && !shot.courierHit) {
            const float reach = shot.radius + courier_.radius;
            const glm::vec2 delta = courier_.position - shot.position;
            if (glm::dot(delta, delta) <= reach * reach) {
                shot.courierHit = true;
                const int damage = shot.damage;
                const int owner = shot.owner;
                const glm::vec2 impact = courier_.position;
                applyCourierDamage(damage, owner);
                if (shot.splashRadius > 0.0f) {
                    const int splashDamage =
                        std::max(1, static_cast<int>(std::lround(damage * shot.splashDamageScale)));
                    applySplash(impact, shot.splashRadius, splashDamage, owner, shot);
                    events_.push_back({GameEventType::ProjectileBurst, impact, owner,
                                       static_cast<int>(std::lround(shot.splashRadius * 100.0f)),
                                       shot.visual});
                }
                if (shot.chainCount > 0) {
                    const int chainDamage =
                        std::max(1, static_cast<int>(std::lround(damage * shot.chainDamageScale)));
                    applyChain(impact, shot.chainCount, shot.chainRange, chainDamage, owner, shot);
                }
                if (shot.pierce <= 1) {
                    projectiles_.retire(p);
                } else {
                    --shot.pierce;
                }
            }
        }
    }

    // 2. Enemy shots vs player ships.
    for (std::uint32_t s = 0; s < enemyShots_.shots().size(); ++s) {
        EnemyShot& shot = enemyShots_.shots()[s];
        if (!shot.alive) {
            continue;
        }
        for (int i = 0; i < playerCount_; ++i) {
            Player& ship = players_[static_cast<std::size_t>(i)];
            if (!ship.isAlive() || ship.isInvulnerable()) {
                continue;
            }
            const float reach = shot.radius + config_.tuning.playerRadius;
            const glm::vec2 delta = ship.position() - shot.position;
            if (glm::dot(delta, delta) > reach * reach) {
                continue;
            }
            const int damage = shot.damage;
            enemyShots_.retire(s);
            damagePlayer(i, damage);
            break;
        }
    }

    // 3. Enemy bodies vs player ships: both are destroyed on contact.
    for (std::uint32_t e = 0; e < enemies_.enemies().size(); ++e) {
        Enemy& enemy = enemies_.enemies()[e];
        if (!enemy.alive) {
            continue;
        }
        for (int i = 0; i < playerCount_; ++i) {
            Player& ship = players_[static_cast<std::size_t>(i)];
            if (!ship.isAlive() || ship.isInvulnerable()) {
                continue;
            }
            const float reach = enemy.radius + config_.tuning.playerRadius;
            const glm::vec2 delta = ship.position() - enemy.position;
            if (glm::dot(delta, delta) > reach * reach) {
                continue;
            }
            const glm::vec2 deathPosition = enemy.position;
            const int archetype = static_cast<int>(enemy.archetype);
            removeEnemy(e);
            events_.push_back({GameEventType::EnemyDestroyed, deathPosition, i, 0, archetype});
            damagePlayer(i, config_.tuning.enemyCollisionDamage);
            break;
        }
    }

    // 3b. Courier body vs player ships: one normal hit per pass to the ship; the
    // courier itself is not destroyed, scored or interrupted by contact.
    if (courier_.alive && courier_.targetable && !courier_.resolved &&
        courier_.contactCooldown <= 0.0f) {
        for (int i = 0; i < playerCount_; ++i) {
            const Player& ship = players_[static_cast<std::size_t>(i)];
            if (!ship.isAlive() || ship.isInvulnerable()) {
                continue;
            }
            const float reach = courier_.radius + config_.tuning.playerRadius;
            const glm::vec2 delta = ship.position() - courier_.position;
            if (glm::dot(delta, delta) > reach * reach) {
                continue;
            }
            courier_.contactCooldown = 0.8f;  // one hit per overlapping pass
            damagePlayer(i, config_.tuning.enemyCollisionDamage);
            break;
        }
    }

    // 4. Hazard bodies vs player ships: one normal player hit through the
    // existing damage/invulnerability pipeline, the rock is consumed, no score,
    // pickups or split children. Invulnerable ships are skipped so overlapping
    // rocks cannot chain-consume lives; the earliest (deepest) contact wins.
    for (std::uint32_t h = 0; h < hazards_.hazards().size(); ++h) {
        Hazard& hazard = hazards_.hazards()[h];
        if (!hazard.alive || hazard.contactGrace > 0.0f) {
            continue;
        }
        int hitPlayer = -1;
        float bestDistanceSq = std::numeric_limits<float>::max();
        for (int i = 0; i < playerCount_; ++i) {
            const Player& ship = players_[static_cast<std::size_t>(i)];
            if (!ship.isAlive() || ship.isInvulnerable()) {
                continue;
            }
            const float reach = hazard.radius + config_.tuning.playerRadius;
            const glm::vec2 delta = ship.position() - hazard.position;
            const float distanceSq = glm::dot(delta, delta);
            if (distanceSq > reach * reach) {
                continue;
            }
            if (distanceSq < bestDistanceSq) {
                bestDistanceSq = distanceSq;
                hitPlayer = i;
            }
        }
        if (hitPlayer < 0) {
            continue;
        }
        const glm::vec2 impact = hazard.position;
        const int size = static_cast<int>(hazard.size);
        const int temperature = static_cast<int>(hazard.temperature);
        hazards_.retire(h);
        events_.push_back({GameEventType::HazardDestroyed, impact, hitPlayer, 0, size,
                           temperature});
        damagePlayer(hitPlayer, config_.tuning.enemyCollisionDamage);
    }
}

// --- Phase 6: pickups, drops, shot traits ------------------------------------

bool GameSession::isMarked(const Projectile& shot, std::uint32_t enemyIndex) const noexcept {
    if (enemyIndex >= 128u) {
        return false;
    }
    return (shot.hitMask[enemyIndex / 64u] & (std::uint64_t{1} << (enemyIndex % 64u))) != 0;
}

void GameSession::markHit(Projectile& shot, std::uint32_t enemyIndex) noexcept {
    if (enemyIndex >= 128u) {
        return;
    }
    shot.hitMask[enemyIndex / 64u] |= (std::uint64_t{1} << (enemyIndex % 64u));
}

void GameSession::applyEnemyDamage(std::uint32_t enemyIndex, int damage, int owner,
                                   const glm::vec2& damageOrigin, ShotVisual visual,
                                   int damagePath) {
    if (enemyIndex >= enemies_.enemies().size()) {
        return;
    }
    Enemy& enemy = enemies_.enemies()[enemyIndex];
    if (!enemy.alive || damage <= 0) {
        return;
    }
    int effective = damage;
    if (enemy.archetype == EnemyArchetype::Sentinel && enemy.ventRemaining <= 0.0f &&
        sentinelArcCovers(enemy, damageOrigin)) {
        const float multiplier = sentinelDamageMultiplier(visual, damagePath, true);
        effective = std::max(config_.sentinel.armor.minimumDamage,
                             static_cast<int>(std::lround(damage * multiplier)));
        const int prevented = std::max(0, damage - effective);
        if (prevented > 0 && enemy.protectionSoundCooldown <= 0.0f) {
            events_.push_back({GameEventType::SentinelArmorBlocked, enemy.position, owner,
                               prevented, kSentinelDefinitionId});
            enemy.protectionSoundCooldown = 0.08f;  // presentation throttle per Sentinel
        }
    }
    effective = std::max(1, effective);
    enemy.health -= effective;
    enemy.hitFlash = 0.12f;
    if (owner >= 0 && owner < playerCount_) {
        players_[static_cast<std::size_t>(owner)].addDamageDealt(effective);
    }
    events_.push_back({GameEventType::EnemyHit, enemy.position, owner, effective,
                       static_cast<int>(enemy.archetype)});

    if (enemy.health <= 0) {
        const glm::vec2 deathPosition = enemy.position;
        const int scoreValue = enemy.scoreValue;
        const int archetype = static_cast<int>(enemy.archetype);
        const bool escort = enemy.escort;
        const bool salvage = enemy.salvageEligible;
        removeEnemy(enemyIndex);
        awardScore(scoreValue, owner);
        events_.push_back(
            {GameEventType::EnemyDestroyed, deathPosition, owner, scoreValue, archetype});
        // Escorts never roll random drops during the courier encounter (§3.6).
        tryDropPickup(deathPosition, !escort && salvage);
    }
}

void GameSession::applySplash(const glm::vec2& center, float radius, int damage, int owner,
                              Projectile& shot) {
    for (std::uint32_t e = 0; e < enemies_.enemies().size(); ++e) {
        const Enemy& enemy = enemies_.enemies()[e];
        if (!enemy.alive || isMarked(shot, e)) {
            continue;
        }
        const float reach = radius + enemy.radius;
        const glm::vec2 delta = enemy.position - center;
        if (glm::dot(delta, delta) > reach * reach) {
            continue;
        }
        markHit(shot, e);
        applyEnemyDamage(e, damage, owner, center, static_cast<ShotVisual>(shot.visual), 1);
    }
    // Cinder splash also affects environmental hazards within the same radius.
    for (std::uint32_t h = 0; h < hazards_.hazards().size(); ++h) {
        const Hazard& hazard = hazards_.hazards()[h];
        if (!hazard.alive || isMarkedHazard(shot, h)) {
            continue;
        }
        const float reach = radius + hazard.radius;
        const glm::vec2 delta = hazard.position - center;
        if (glm::dot(delta, delta) > reach * reach) {
            continue;
        }
        markHazardHit(shot, h);
        applyHazardDamage(h, damage, owner, &shot);
    }
    // Cinder splash also catches the bonus courier when it is targetable.
    if (courier_.alive && courier_.targetable && !courier_.resolved && !shot.courierHit) {
        const float reach = radius + courier_.radius;
        const glm::vec2 delta = courier_.position - center;
        if (glm::dot(delta, delta) <= reach * reach) {
            shot.courierHit = true;
            applyCourierDamage(damage, owner);
        }
    }
}

void GameSession::applyChain(const glm::vec2& center, int count, float range, int damage,
                             int owner, Projectile& shot) {
    for (int n = 0; n < count; ++n) {
        int bestEnemy = -1;
        int bestHazard = -1;
        float bestDistanceSq = range * range;
        for (std::uint32_t e = 0; e < enemies_.enemies().size(); ++e) {
            const Enemy& enemy = enemies_.enemies()[e];
            if (!enemy.alive || isMarked(shot, e)) {
                continue;
            }
            const glm::vec2 delta = enemy.position - center;
            const float distanceSq = glm::dot(delta, delta);
            if (distanceSq <= bestDistanceSq) {
                bestDistanceSq = distanceSq;
                bestEnemy = static_cast<int>(e);
                bestHazard = -1;
            }
        }
        // Arc Coil chains between valid asteroids and enemies alike.
        for (std::uint32_t h = 0; h < hazards_.hazards().size(); ++h) {
            const Hazard& hazard = hazards_.hazards()[h];
            if (!hazard.alive || isMarkedHazard(shot, h)) {
                continue;
            }
            const glm::vec2 delta = hazard.position - center;
            const float distanceSq = glm::dot(delta, delta);
            if (distanceSq < bestDistanceSq) {
                bestDistanceSq = distanceSq;
                bestHazard = static_cast<int>(h);
                bestEnemy = -1;
            }
        }
        bool bestCourier = false;
        if (courier_.alive && courier_.targetable && !courier_.resolved && !shot.courierHit) {
            const glm::vec2 delta = courier_.position - center;
            const float distanceSq = glm::dot(delta, delta);
            if (distanceSq < bestDistanceSq) {
                bestDistanceSq = distanceSq;
                bestCourier = true;
                bestEnemy = -1;
                bestHazard = -1;
            }
        }
        if (bestEnemy >= 0) {
            markHit(shot, static_cast<std::uint32_t>(bestEnemy));
            applyEnemyDamage(static_cast<std::uint32_t>(bestEnemy), damage, owner, center,
                             static_cast<ShotVisual>(shot.visual), 2);
        } else if (bestHazard >= 0) {
            markHazardHit(shot, static_cast<std::uint32_t>(bestHazard));
            applyHazardDamage(static_cast<std::uint32_t>(bestHazard), damage, owner, &shot);
        } else if (bestCourier) {
            shot.courierHit = true;
            applyCourierDamage(damage, owner);
        } else {
            break;
        }
    }
}

// --- Phase 6d-2: environmental hazards (asteroids) ---------------------------

namespace {

constexpr float kHazardDegToRad = 0.017453292519943295f;
constexpr std::uint32_t kMaxActiveHazards = 48;  // design §1.10
constexpr int kMaxBigHazards = 8;
constexpr int kMaxRicochetHazards = 6;
constexpr float kHazardAlternatingPeriod = 4.0f;
constexpr float kHazardMinDownSpeed = 45.0f / 40.0f;  // 45 reference px/s downward
constexpr float kHazardSplitImpulseMin = 65.0f / 40.0f;
constexpr float kHazardSplitImpulseMax = 105.0f / 40.0f;
constexpr float kHazardSplitInherit = 0.55f;
constexpr float kHazardRicochetRetain = 0.92f;

// Angular speed ranges by size (degrees per second, design §1.5).
void hazardRotationRange(HazardSize size, float* minDeg, float* maxDeg) {
    switch (size) {
        case HazardSize::Big:
            *minDeg = 12.0f;
            *maxDeg = 38.0f;
            break;
        case HazardSize::Small:
            *minDeg = 30.0f;
            *maxDeg = 85.0f;
            break;
        case HazardSize::Fragment:
        default:
            *minDeg = 55.0f;
            *maxDeg = 130.0f;
            break;
    }
}

}  // namespace

HazardSize GameSession::sampleHazardSize(const HazardProfile& profile) noexcept {
    const float total = profile.mixBig + profile.mixSmall + profile.mixFragment;
    if (total <= 0.0f) {
        return HazardSize::Small;
    }
    const float roll = nextRandom() * total;
    if (roll < profile.mixBig) {
        return HazardSize::Big;
    }
    if (roll < profile.mixBig + profile.mixSmall) {
        return HazardSize::Small;
    }
    return HazardSize::Fragment;
}

HazardTemperature GameSession::sampleHazardTemperature(const HazardProfile& profile) noexcept {
    const float total = profile.tempCold + profile.tempEmber + profile.tempSolar;
    if (total <= 0.0f) {
        return HazardTemperature::Cold;
    }
    const float roll = nextRandom() * total;
    if (roll < profile.tempCold) {
        return HazardTemperature::Cold;
    }
    if (roll < profile.tempCold + profile.tempEmber) {
        return HazardTemperature::Ember;
    }
    return HazardTemperature::Solar;
}

bool GameSession::isMarkedHazard(const Projectile& shot,
                                 std::uint32_t hazardIndex) const noexcept {
    if (hazardIndex >= 128u) {
        return false;
    }
    return (shot.hazardMask[hazardIndex / 64u] &
            (std::uint64_t{1} << (hazardIndex % 64u))) != 0;
}

void GameSession::markHazardHit(Projectile& shot, std::uint32_t hazardIndex) noexcept {
    if (hazardIndex >= 128u) {
        return;
    }
    shot.hazardMask[hazardIndex / 64u] |= (std::uint64_t{1} << (hazardIndex % 64u));
}

Hazard GameSession::makeHazard(HazardSize size, HazardTemperature temperature,
                               const HazardProfile& profile, const glm::vec2& position,
                               float speed, float angleDeg) {
    const HazardBand band = hazardBand(wave_);
    const HazardSizeStats& stats = size == HazardSize::Big     ? band.big
                                   : size == HazardSize::Small ? band.small
                                                               : band.fragment;
    const TemperatureModifiers mods = hazardTemperatureModifiers(temperature);
    const float difficulty = 1.0f;  // standard tier (difficulty tiers arrive with Phase 6d-1)
    const float coop = playerCount_ >= 2 ? config_.hazards.coopHealthScale : 1.0f;
    const float waveHealth =
        1.0f + config_.wave.healthScalePerWave * static_cast<float>(wave_ - 1);

    Hazard hazard;
    hazard.size = size;
    hazard.temperature = temperature;
    hazard.band = std::clamp(wave_, 1, 10);
    hazard.position = position;
    hazard.radius = stats.radius;
    hazard.visualDiameter = stats.visualDiameter;
    hazard.maxHealth = std::max(
        1, static_cast<int>(std::lround(static_cast<float>(stats.health) * mods.health *
                                        difficulty * coop * waveHealth)));
    hazard.health = hazard.maxHealth;
    hazard.scoreValue = static_cast<int>(
                            std::lround(static_cast<float>(stats.score) * mods.score / 5.0f)) *
                        5;
    const float angle = angleDeg * kHazardDegToRad;
    hazard.velocity = glm::vec2(std::sin(angle), -std::cos(angle)) * (speed * mods.speed);
    float rotMin = 30.0f;
    float rotMax = 85.0f;
    hazardRotationRange(size, &rotMin, &rotMax);
    hazard.angularSpeed =
        (rotMin + (rotMax - rotMin) * nextRandom()) * (nextRandom() < 0.5f ? -1.0f : 1.0f);
    hazard.rotation = nextRandom() * 360.0f;
    hazard.lifetime = config_.hazards.maxLifetime;
    hazard.ricochet = profile.movement == HazardMovement::Ricochet;
    hazard.alternating = profile.movement == HazardMovement::Alternating;
    hazard.alternateTimer = kHazardAlternatingPeriod;
    hazard.alternateAngle = angleDeg;
    return hazard;
}

void GameSession::spawnHazardRoot(const HazardProfile& profile, bool allowBig,
                                  std::uint32_t maxActive) {
    if (hazards_.activeCount() >= maxActive) {
        return;
    }
    const glm::vec2 half = config_.tuning.playfieldHalfExtents;

    // Normal top-entry hazards begin 40..100 reference pixels above the upper
    // boundary (1.0..2.5 world units at 40 px/unit).
    const float spawnY = half.y + 1.0f + nextRandom() * 1.5f;
    float baseX = (nextRandom() * 2.0f - 1.0f) * (half.x - 1.5f);
    float baseAngle = 0.0f;
    int count = 1;

    const float lo = std::min(std::abs(profile.angleMinDeg), std::abs(profile.angleMaxDeg));
    const float hi = std::max(std::abs(profile.angleMinDeg), std::abs(profile.angleMaxDeg));
    switch (profile.movement) {
        case HazardMovement::Drift:
            baseAngle =
                profile.angleMinDeg + (profile.angleMaxDeg - profile.angleMinDeg) * nextRandom();
            break;
        case HazardMovement::Crossing:
            baseAngle = (nextRandom() < 0.5f ? -1.0f : 1.0f) * (lo + (hi - lo) * nextRandom());
            break;
        case HazardMovement::Cluster:
            count = std::clamp(2 + static_cast<int>(nextRandom() * 3.0f), 2, 4);
            baseAngle = (nextRandom() < 0.5f ? -1.0f : 1.0f) * (lo + (hi - lo) * nextRandom());
            break;
        case HazardMovement::Converging: {
            const float side = nextRandom() < 0.5f ? -1.0f : 1.0f;
            baseX = side * half.x * (0.55f + 0.40f * nextRandom());
            baseAngle = -side * (lo + (hi - lo) * nextRandom());
            break;
        }
        case HazardMovement::Alternating:
            baseAngle = static_cast<float>(hazardAlternateSign_) * (lo + (hi - lo) * nextRandom());
            break;
        case HazardMovement::Ricochet:
            baseAngle =
                profile.angleMinDeg + (profile.angleMaxDeg - profile.angleMinDeg) * nextRandom();
            break;
    }

    for (int i = 0; i < count; ++i) {
        if (hazards_.activeCount() >= maxActive) {
            break;
        }
        HazardSize size = sampleHazardSize(profile);
        HazardTemperature temperature = sampleHazardTemperature(profile);
        if (!allowBig && size == HazardSize::Big) {
            // Drift Cache pressure prefers small rocks and fragments only.
            size = HazardSize::Small;
        }
        if (size == HazardSize::Big) {
            int bigCount = 0;
            int ricochetCount = 0;
            for (const Hazard& other : hazards_.hazards()) {
                if (!other.alive) {
                    continue;
                }
                if (other.size == HazardSize::Big) {
                    ++bigCount;
                }
                if (other.ricochet) {
                    ++ricochetCount;
                }
            }
            if (bigCount >= kMaxBigHazards) {
                size = HazardSize::Small;
            }
            if (profile.movement == HazardMovement::Ricochet && ricochetCount >= kMaxRicochetHazards) {
                continue;
            }
        } else if (profile.movement == HazardMovement::Ricochet) {
            int ricochetCount = 0;
            for (const Hazard& other : hazards_.hazards()) {
                if (other.alive && other.ricochet) {
                    ++ricochetCount;
                }
            }
            if (ricochetCount >= kMaxRicochetHazards) {
                continue;
            }
        }

        glm::vec2 position{baseX, spawnY};
        float angle = baseAngle;
        if (count > 1) {
            // Cluster members share the group direction with individual
            // position and velocity offsets.
            const float offsetAngle = nextRandom() * 6.2831853f;
            const float offsetDistance = 0.35f + nextRandom() * 0.65f;
            position.x += std::cos(offsetAngle) * offsetDistance;
            position.y += std::sin(offsetAngle) * offsetDistance * 0.6f;
            angle = baseAngle + (nextRandom() * 2.0f - 1.0f) * 5.0f;
        }
        position.x = std::clamp(position.x, -half.x + 1.0f, half.x - 1.0f);

        const float speed = profile.speedMin + (profile.speedMax - profile.speedMin) * nextRandom();
        Hazard hazard = makeHazard(size, temperature, profile, position, speed, angle);
        if (count > 1) {
            hazard.velocity *= 0.9f + nextRandom() * 0.2f;
        }
        if (hazards_.spawn(hazard) < 0) {
            break;
        }
    }
}

void GameSession::updateHazards(float dt) {
    const HazardConfig& hc = config_.hazards;
    const glm::vec2 half = config_.tuning.playfieldHalfExtents;

    // Spawn root hazards while the wave is active; the intermission retires
    // whatever is left on the field.
    if (hc.enabled && state_ == SessionState::Playing && waveState_ != WaveState::Intermission) {
        // Alternating streams flip their lateral direction every 4 seconds.
        hazardAlternateTimer_ -= dt;
        if (hazardAlternateTimer_ <= 0.0f) {
            hazardAlternateTimer_ += kHazardAlternatingPeriod;
            hazardAlternateSign_ = -hazardAlternateSign_;
            for (Hazard& hazard : hazards_.hazards()) {
                if (hazard.alive && hazard.alternating) {
                    hazard.velocity.x = -hazard.velocity.x;
                }
            }
        }
        const HazardProfile& profile = hc.profileForWave(wave_);
        const bool supplyRun = encounterKind_ == EncounterKind::SupplyRun && !encounterResolved_;
        float density = profile.density * (playerCount_ >= 2 ? hc.coopDensityScale : 1.0f);
        if (supplyRun) {
            density *= config_.supplyRun.hazardDensityMultiplier;
        }
        // Clamp the accumulator so a paused/discarded stretch never turns into
        // a sudden burst of catch-up spawns.
        hazardSpawnAccumulator_ = std::min(hazardSpawnAccumulator_ + density * dt, 2.0f);
        while (hazardSpawnAccumulator_ >= 1.0f) {
            hazardSpawnAccumulator_ -= 1.0f;
            if (supplyRun) {
                spawnHazardRoot(profile, config_.supplyRun.allowBigAsteroids,
                                static_cast<std::uint32_t>(
                                    std::clamp(config_.supplyRun.maxHazards, 0, 48)));
            } else {
                spawnHazardRoot(profile);
            }
        }
    }

    for (std::uint32_t i = 0; i < hazards_.hazards().size(); ++i) {
        Hazard& hazard = hazards_.hazards()[i];
        if (!hazard.alive) {
            continue;
        }
        hazard.age += dt;
        hazard.rotation += hazard.angularSpeed * dt;
        if (hazard.rotation >= 360.0f || hazard.rotation <= -360.0f) {
            hazard.rotation = std::fmod(hazard.rotation, 360.0f);
        }
        if (hazard.hitFlash > 0.0f) {
            hazard.hitFlash = std::max(0.0f, hazard.hitFlash - dt);
        }
        if (hazard.contactGrace > 0.0f) {
            hazard.contactGrace = std::max(0.0f, hazard.contactGrace - dt);
        }
        hazard.position += hazard.velocity * dt;

        // Ricochet: reflect from lateral boundaries only, at most twice,
        // keeping 92% of horizontal velocity and always moving downward.
        if (hazard.ricochet && hazard.reflections < 2) {
            const float left = -half.x + hazard.radius;
            const float right = half.x - hazard.radius;
            if (hazard.position.x < left && hazard.velocity.x < 0.0f) {
                hazard.position.x = left;
                hazard.velocity.x = -hazard.velocity.x * kHazardRicochetRetain;
                ++hazard.reflections;
            } else if (hazard.position.x > right && hazard.velocity.x > 0.0f) {
                hazard.position.x = right;
                hazard.velocity.x = -hazard.velocity.x * kHazardRicochetRetain;
                ++hazard.reflections;
            }
            if (hazard.velocity.y > -kHazardMinDownSpeed) {
                hazard.velocity.y = -kHazardMinDownSpeed;
            }
        }

        // Retire when the whole collision circle has left the playfield plus
        // the retirement margin, or when the lifetime cap is reached. The top
        // check waits until the rock has had time to enter the playfield.
        const float outerX = half.x + hc.retirementMargin + hazard.radius;
        const float outerBottom = -half.y - hc.retirementMargin - hazard.radius;
        const float outerTop = half.y + hc.retirementMargin + hazard.radius;
        const bool outside = hazard.position.x < -outerX || hazard.position.x > outerX ||
                             hazard.position.y < outerBottom ||
                             (hazard.age > 1.0f && hazard.position.y > outerTop);
        if (hazard.age >= hazard.lifetime || outside) {
            hazards_.retire(i);
        }
    }
}

void GameSession::applyHazardDamage(std::uint32_t hazardIndex, int damage, int owner,
                                    Projectile* shot) {
    if (hazardIndex >= hazards_.hazards().size() || damage <= 0) {
        return;
    }
    Hazard& hazard = hazards_.hazards()[hazardIndex];
    if (!hazard.alive) {
        return;
    }
    hazard.health -= damage;
    hazard.hitFlash = 0.12f;
    if (owner >= 0 && owner < playerCount_) {
        players_[static_cast<std::size_t>(owner)].addDamageDealt(damage);
    }
    events_.push_back({GameEventType::HazardHit, hazard.position, owner, damage,
                       static_cast<int>(hazard.size), static_cast<int>(hazard.temperature)});

    if (hazard.health > 0) {
        return;
    }
    const Hazard parent = hazard;
    hazards_.retire(hazardIndex);
    awardScore(parent.scoreValue, owner);
    events_.push_back({GameEventType::HazardDestroyed, parent.position, owner, parent.scoreValue,
                       static_cast<int>(parent.size), static_cast<int>(parent.temperature)});
    // Only Big rocks fragment, and never when they came from a split or when
    // a player rammed them (contact retires them in resolveCollisions).
    if (parent.size == HazardSize::Big && !parent.fromSplit) {
        splitHazard(parent, shot);
    }
}

void GameSession::splitHazard(const Hazard& parent, Projectile* shot) {
    const HazardConfig& hc = config_.hazards;
    const HazardBand band = hazardBand(parent.band);
    const HazardSizeStats& childStats = band.small;
    const TemperatureModifiers mods = hazardTemperatureModifiers(parent.temperature);
    const float coop = playerCount_ >= 2 ? hc.coopHealthScale : 1.0f;
    const float waveHealth =
        1.0f + config_.wave.healthScalePerWave * static_cast<float>(wave_ - 1);
    const float childHealth =
        static_cast<float>(childStats.health) * mods.health * coop * waveHealth;
    const int childScore = static_cast<int>(
                               std::lround(static_cast<float>(childStats.score) * mods.score /
                                           5.0f)) *
                           5;
    const glm::vec2 inherited = parent.velocity * kHazardSplitInherit;
    const float baseRotation = nextRandom() * 6.2831853f;

    for (int i = 0; i < 3; ++i) {
        Hazard child;
        child.size = HazardSize::Small;
        child.temperature = parent.temperature;
        child.band = parent.band;
        child.radius = childStats.radius;
        child.visualDiameter = childStats.visualDiameter;
        child.maxHealth = std::max(1, static_cast<int>(std::lround(childHealth)));
        child.health = child.maxHealth;
        child.scoreValue = childScore;
        child.fromSplit = true;
        child.lifetime = hc.maxLifetime;
        child.contactGrace = hc.contactGrace;
        child.rotation = nextRandom() * 360.0f;
        child.angularSpeed =
            (30.0f + 55.0f * nextRandom()) * (nextRandom() < 0.5f ? -1.0f : 1.0f);

        // Children spawn around the parent centre at ~120 degrees apart. If an
        // impulse would place a child inside an active player's collision
        // circle, try another orientation; failing that, extend its grace.
        glm::vec2 position = parent.position;
        glm::vec2 velocity = inherited;
        for (int attempt = 0; attempt < 4; ++attempt) {
            const float angle =
                baseRotation + (2.0f * 3.14159265358979f / 3.0f) * static_cast<float>(i) +
                static_cast<float>(attempt) * 1.0471976f;
            const float impulseSpeed =
                kHazardSplitImpulseMin +
                (kHazardSplitImpulseMax - kHazardSplitImpulseMin) * nextRandom();
            const glm::vec2 impulse{std::cos(angle), std::sin(angle)};
            position = parent.position + impulse * (parent.radius * 0.55f);
            velocity = inherited + impulse * impulseSpeed;
            if (velocity.y > -kHazardMinDownSpeed) {
                velocity.y = -kHazardMinDownSpeed;
            }
            bool overlapsPlayer = false;
            for (int p = 0; p < playerCount_; ++p) {
                const Player& ship = players_[static_cast<std::size_t>(p)];
                if (!ship.isAlive()) {
                    continue;
                }
                const float reach = child.radius + config_.tuning.playerRadius;
                const glm::vec2 delta = ship.position() - position;
                if (glm::dot(delta, delta) < reach * reach) {
                    overlapsPlayer = true;
                    break;
                }
            }
            if (!overlapsPlayer) {
                break;
            }
            child.contactGrace = std::max(child.contactGrace, 0.60f);
        }
        child.position = position;
        child.velocity = velocity;
        const int index = hazards_.spawn(child);
        if (index >= 0 && shot != nullptr) {
            // Same-resolution splash/chain/pierce must not hit these children.
            markHazardHit(*shot, static_cast<std::uint32_t>(index));
        }
    }
}

// --- Phase 6d-2B: bonus courier (Orivyn Relay) and Drift Cache ---------------

namespace {

// Nominal courier path windows (§3.4); the state clock is exact so the 15 s
// warning and 18 s deadline never drift.
constexpr float kCourierEnterEnd = 1.5f;
constexpr float kCourierTraverseEnd = 6.0f;
constexpr float kCourierReturnEnd = 10.5f;
constexpr float kCourierEntryPulse = 0.35f;  // targetable once the entry pulse passes
constexpr float kCourierEscortDelay = 0.55f;
// Authored travel region (§3.4) as fractions of the playfield; height is
// measured from the top edge (0 = top, 1 = bottom).
constexpr float kCourierMinXFraction = 0.12f;
constexpr float kCourierMaxXFraction = 0.88f;
constexpr float kCourierMinYFraction = 0.18f;
constexpr float kCourierMaxYFraction = 0.42f;
constexpr float kCourierEnterYFraction = 0.22f;
constexpr float kCourierReturnYFraction = 0.35f;
constexpr float kCourierWarningExitYFraction = 0.06f;
constexpr float kCourierEscapedYFraction = -0.30f;

}  // namespace

void GameSession::beginEncounterForWave() {
    encounterKind_ = EncounterKind::None;
    encounterResolved_ = true;
    courier_ = Courier{};
    supplyRunTime_ = 0.0f;
    supplyDeliveredMask_ = 0;

    const int chapter = campaignChapterForWave(wave_);
    encounterChapter_ = chapter;
    if (chapter != lastChapter_) {
        // Chapter transition resets the chapter-level Nova Bomb launch history.
        lastChapter_ = chapter;
        bombLaunchedThisChapter_ = false;
    }
    if (campaignLocalWave(wave_) != kCourierLocalWave) {
        return;
    }

    // Eligibility is evaluated once, here at local wave 9 entry. `courier.enabled`
    // is the master switch for bonus encounters; with it off the wave is ordinary.
    if (!config_.courier.enabled) {
        return;
    }
    const bool courierAllowed =
        chapter != kHazardOnlyChapter && config_.courier.statsForChapter(chapter) != nullptr;
    const bool bombLaunched = config_.courier.phase6bEnabled && bombLaunchedThisChapter_;
    if (courierAllowed && !bombLaunched) {
        encounterKind_ = EncounterKind::Courier;
        encounterResolved_ = false;
        spawnCourier();
        return;
    }
    // Chapter 5 (Shatterveil) and Nova Bomb chapters use the Drift Cache.
    if (config_.supplyRun.enabled) {
        encounterKind_ = EncounterKind::SupplyRun;
        encounterResolved_ = false;
    }
}

void GameSession::spawnCourier() {
    const CourierConfig& cc = config_.courier;
    const CourierChapterStats* stats = cc.statsForChapter(encounterChapter_);
    if (stats == nullptr) {
        encounterKind_ = EncounterKind::None;
        encounterResolved_ = true;
        return;
    }
    const glm::vec2 half = config_.tuning.playfieldHalfExtents;
    Courier c;
    c.alive = true;
    c.resolved = false;
    c.destroyed = false;
    c.targetable = false;
    c.state = CourierState::Entering;
    c.radius = cc.radius;
    c.visualWidth = cc.visualWidth;
    c.visualHeight = cc.visualHeight;
    c.entrySide = nextRandom() < 0.5f ? -1 : 1;
    // Enter from the upper corner on the chosen side, just above the top edge.
    const float entryNormX = c.entrySide < 0 ? kCourierMinXFraction : kCourierMaxXFraction;
    c.entryPoint = {-half.x + entryNormX * 2.0f * half.x, half.y + 0.06f * 2.0f * half.y};
    c.position = c.entryPoint;
    c.velocity = {0.0f, -cc.travelSpeed * 0.5f};
    c.chapter = encounterChapter_;
    // Authored chapter HP, scaled only by difficulty (standard 1.0) and the
    // two-player co-op multiplier; never by the ordinary wave HP scaling.
    const float coop = playerCount_ >= 2 ? cc.coopHealthScale : 1.0f;
    c.maxHealth =
        std::max(1, static_cast<int>(std::lround(static_cast<float>(stats->health) * coop)));
    c.health = c.maxHealth;
    c.scoreValue = stats->score;
    c.escapeDeadline = cc.escapeDeadline;
    c.escapeWarning = cc.escapeWarning;
    c.pathSpeedMultiplier = stats->pathSpeedMultiplier;
    c.shotInterval = stats->shotInterval > 0.0f ? stats->shotInterval : cc.shotInterval;
    c.initialFireDelay = cc.initialFireDelay;
    c.fireCooldown = cc.initialFireDelay;
    c.shotSpeed = cc.shotSpeed;
    c.aimTelegraphDuration = cc.aimTelegraph;
    c.shotDamage = cc.shotDamage;
    courier_ = c;
    events_.push_back({GameEventType::CourierSpawned, courier_.position, -1,
                       static_cast<int>(std::lround(courier_.escapeDeadline * 1000.0f)),
                       kCourierDefinitionId});
}

glm::vec2 GameSession::courierTarget() const noexcept {
    const Courier& c = courier_;
    const glm::vec2 half = config_.tuning.playfieldHalfExtents;
    const float side = static_cast<float>(c.entrySide);  // -1 left, +1 right
    const auto norm = [&](float nx, float ny) {
        return glm::vec2(-half.x + nx * 2.0f * half.x, half.y - ny * 2.0f * half.y);
    };
    const float homeX = side < 0 ? 0.14f : 0.86f;
    const float farX = side < 0 ? 0.86f : 0.14f;
    switch (c.state) {
        case CourierState::Entering:
            return norm(homeX, kCourierEnterYFraction);
        case CourierState::Traverse:
            return norm(farX, kCourierEnterYFraction);
        case CourierState::Return:
            return norm(homeX, kCourierReturnYFraction);
        case CourierState::Evade: {
            // Two shorter lateral arcs with readable course changes.
            const float warningStart =
                std::max(kCourierReturnEnd + 0.5f, c.escapeDeadline - c.escapeWarning);
            const float split = (kCourierReturnEnd + warningStart) * 0.5f;
            if (c.elapsed < split) {
                return norm(side < 0 ? 0.60f : 0.40f, 0.30f);
            }
            return norm(side < 0 ? 0.30f : 0.70f, 0.36f);
        }
        case CourierState::EscapeWarning:
            // Climb to the exit lane near the top edge and hold there.
            return norm(side < 0 ? 0.30f : 0.70f, kCourierWarningExitYFraction);
        case CourierState::Escaping:
        case CourierState::Resolved:
        default:
            // Leave through the upper boundary.
            return norm(side < 0 ? 0.30f : 0.70f, kCourierEscapedYFraction);
    }
}

void GameSession::updateCourier(float dt) {
    Courier& c = courier_;
    if (!c.alive && !c.resolved) {
        return;
    }
    const glm::vec2 half = config_.tuning.playfieldHalfExtents;
    const float speed = config_.courier.travelSpeed * c.pathSpeedMultiplier;
    if (c.resolved) {
        c.resolvedAge += dt;
        if (c.hitFlash > 0.0f) {
            c.hitFlash = std::max(0.0f, c.hitFlash - dt);
        }
        if (c.contactCooldown > 0.0f) {
            c.contactCooldown = std::max(0.0f, c.contactCooldown - dt);
        }
        if (!c.alive) {
            return;  // destroyed: hull separation is presentation only
        }
        // Escaped: keep climbing out through the upper boundary.
        const glm::vec2 target = courierTarget();
        const glm::vec2 to = target - c.position;
        const float dist = glm::length(to);
        glm::vec2 desired{0.0f, 0.0f};
        if (dist > 1.0e-3f) {
            desired = to / dist * std::min(speed, dist * 2.5f);
        }
        const float blend = 1.0f - std::exp(-dt * 6.0f);
        c.velocity += (desired - c.velocity) * blend;
        c.position += c.velocity * dt;
        const float top = half.y + c.visualHeight;
        if (c.position.y >= top || c.resolvedAge >= config_.courier.exitDuration) {
            c.alive = false;
            c.state = CourierState::Resolved;
        }
        return;
    }

    c.elapsed += dt;
    if (c.hitFlash > 0.0f) {
        c.hitFlash = std::max(0.0f, c.hitFlash - dt);
    }
    if (c.contactCooldown > 0.0f) {
        c.contactCooldown = std::max(0.0f, c.contactCooldown - dt);
    }

    // Path state is derived from the active clock (exact warning/deadline).
    const float warningStart = std::max(kCourierReturnEnd, c.escapeDeadline - c.escapeWarning);
    CourierState nextState = CourierState::Entering;
    if (c.elapsed >= c.escapeDeadline) {
        nextState = CourierState::Escaping;
    } else if (c.elapsed >= warningStart) {
        nextState = CourierState::EscapeWarning;
    } else if (c.elapsed >= kCourierReturnEnd) {
        nextState = CourierState::Evade;
    } else if (c.elapsed >= kCourierTraverseEnd) {
        nextState = CourierState::Return;
    } else if (c.elapsed >= kCourierEnterEnd) {
        nextState = CourierState::Traverse;
    }
    if (nextState != c.state) {
        c.state = nextState;
        if (c.state == CourierState::Escaping) {
            // Final departure: cancel any pending muzzle charge, never fire again.
            c.aimTelegraph = 0.0f;
        }
        if (c.state == CourierState::EscapeWarning && !c.warned) {
            c.warned = true;
            const int remainingMs = static_cast<int>(
                std::lround(std::max(0.0f, c.escapeDeadline - c.elapsed) * 1000.0f));
            events_.push_back({GameEventType::CourierEscapeWarning, c.position, -1, remainingMs,
                               kCourierDefinitionId});
        }
    }
    if (!c.targetable && c.elapsed >= kCourierEntryPulse) {
        c.targetable = true;
    }

    // Steer toward the current waypoint: acceleration-smoothed turns, no
    // teleportation, and the chapter's path speed multiplier changes how fast
    // each leg is covered while the state clock stays fixed.
    const glm::vec2 target = courierTarget();
    const glm::vec2 to = target - c.position;
    const float dist = glm::length(to);
    glm::vec2 desired{0.0f, 0.0f};
    if (dist > 1.0e-3f) {
        desired = to / dist * std::min(speed, dist * 2.5f);
    }
    if (c.state == CourierState::Traverse) {
        // Shallow vertical oscillation during the crossing.
        desired.y += std::cos((c.elapsed - kCourierEnterEnd) * 1.4f) * 0.55f;
    }
    const float blend = 1.0f - std::exp(-dt * 5.0f);
    c.velocity += (desired - c.velocity) * blend;
    c.position += c.velocity * dt;

    // Authored travel region: horizontal centre stays within 12-88 % of the
    // width at all times; the vertical band 18-42 % (from the top) applies
    // while cruising, not during entry or the escape climb.
    const float minX = -half.x + kCourierMinXFraction * 2.0f * half.x;
    const float maxX = -half.x + kCourierMaxXFraction * 2.0f * half.x;
    if (c.position.x < minX) {
        c.position.x = minX;
        if (c.velocity.x < 0.0f) c.velocity.x = 0.0f;
    } else if (c.position.x > maxX) {
        c.position.x = maxX;
        if (c.velocity.x > 0.0f) c.velocity.x = 0.0f;
    }
    if (c.state == CourierState::Traverse || c.state == CourierState::Return ||
        c.state == CourierState::Evade) {
        const float maxY = half.y - kCourierMinYFraction * 2.0f * half.y;
        const float minY = half.y - kCourierMaxYFraction * 2.0f * half.y;
        if (c.position.y > maxY) {
            c.position.y = maxY;
            if (c.velocity.y > 0.0f) c.velocity.y = 0.0f;
        } else if (c.position.y < minY) {
            c.position.y = minY;
            if (c.velocity.y < 0.0f) c.velocity.y = 0.0f;
        }
    }

    // Bank into horizontal motion for presentation.
    const float maxSpeed = std::max(0.01f, speed);
    const float targetRotation = std::clamp(-c.velocity.x / maxSpeed, -1.0f, 1.0f) * 0.22f;
    c.rotation += (targetRotation - c.rotation) * (1.0f - std::exp(-dt * 6.0f));

    // Escorts enter slightly behind the courier.
    if (!c.escortsSpawned && c.elapsed >= kCourierEscortDelay) {
        c.escortsSpawned = true;
        spawnCourierEscorts();
    }

    // Defensive fire: one aimed shot per attack after a 0.30 s muzzle charge,
    // never during entry, departure, destruction or reward presentation.
    const bool canFire = c.targetable &&
                         (c.state == CourierState::Traverse || c.state == CourierState::Return ||
                          c.state == CourierState::Evade ||
                          c.state == CourierState::EscapeWarning);
    if (c.fireCooldown > 0.0f) {
        c.fireCooldown = std::max(0.0f, c.fireCooldown - dt);
    }
    if (c.aimTelegraph > 0.0f) {
        c.aimTelegraph -= dt;
        if (c.aimTelegraph <= 0.0f) {
            c.aimTelegraph = 0.0f;
            fireCourierShot();
        }
    } else if (canFire && c.fireCooldown <= 0.0f) {
        startCourierTelegraph();
        c.fireCooldown = c.aimTargetPlayer >= 0 ? c.shotInterval : 0.25f;
    }
}

void GameSession::spawnCourierEscorts() {
    const CourierChapterStats* stats = config_.courier.statsForChapter(courier_.chapter);
    if (stats == nullptr || stats->escorts.empty()) {
        return;
    }
    const glm::vec2 half = config_.tuning.playfieldHalfExtents;
    const int count = static_cast<int>(stats->escorts.size());
    const float healthScale =
        1.0f + config_.wave.healthScalePerWave * static_cast<float>(wave_ - 1);
    const float side = static_cast<float>(courier_.entrySide);
    for (int i = 0; i < count; ++i) {
        const EnemyArchetype archetype = stats->escorts[static_cast<std::size_t>(i)];
        const EnemyTuning& tuning = config_.enemies.forArchetype(archetype);
        Enemy enemy;
        enemy.archetype = archetype;
        enemy.radius = tuning.radius;
        enemy.fireInterval = tuning.fireInterval;
        enemy.fireCooldown = tuning.fireInterval * (0.7f + 0.25f * static_cast<float>(i));
        enemy.maxHealth = std::max(
            1, static_cast<int>(std::lround(static_cast<float>(tuning.health) * healthScale)));
        enemy.health = enemy.maxHealth;
        enemy.scoreValue = tuning.score;
        enemy.formationSlot = -1;
        enemy.slot = i;
        enemy.escort = true;
        // Flank the courier slightly behind its travel direction.
        const float trailing = side * 1.1f;
        const float lateral = count == 1 ? 0.9f : (i == 0 ? 1.1f : -1.1f);
        enemy.escortOffset = {trailing, lateral};
        // Enter from the same corner just behind the courier.
        enemy.position = courier_.entryPoint +
                         glm::vec2(-side * (0.9f + 0.7f * static_cast<float>(i)),
                                   0.5f + 0.35f * static_cast<float>(i));
        enemy.position.x =
            std::clamp(enemy.position.x, -half.x + 1.0f, half.x - 1.0f);
        enemy.alive = true;
        enemies_.spawn(enemy);
    }
}

void GameSession::updateEscortEnemy(Enemy& enemy, const EnemyTuning& tuning, float dt) {
    const glm::vec2 half = config_.tuning.playfieldHalfExtents;
    const bool guarding = courier_.alive && !courier_.resolved &&
                          (courier_.state == CourierState::Entering ||
                           courier_.state == CourierState::Traverse);
    glm::vec2 next = enemy.position;
    if (guarding) {
        // Hold an approximate flanking offset while the courier crosses.
        const glm::vec2 target = courier_.position + enemy.escortOffset;
        const float blend = 1.0f - std::exp(-dt * 3.5f);
        next = enemy.position + (target - enemy.position) * blend;
    } else {
        // Break into ordinary attack movement: descend with the archetype's weave.
        const float sway =
            std::cos(enemy.age * tuning.swayFrequency + static_cast<float>(enemy.slot) * 1.1f) *
            tuning.swayAmplitude * tuning.swayFrequency;
        next.x += sway * dt;
        next.y -= tuning.speed * dt;
    }
    next.x = std::clamp(next.x, -half.x + enemy.radius, half.x - enemy.radius);
    enemy.velocity = dt > 0.0f ? (next - enemy.position) / dt : glm::vec2{0.0f, 0.0f};
    enemy.position = next;
}

void GameSession::startCourierTelegraph() {
    Courier& c = courier_;
    // Alternate between valid co-op targets; fall back to the remaining one.
    int startIndex = 0;
    if (playerCount_ > 1 && c.lastTargetPlayer >= 0) {
        startIndex = (c.lastTargetPlayer + 1) % playerCount_;
    }
    int target = -1;
    for (int i = 0; i < playerCount_; ++i) {
        const int candidate = (startIndex + i) % playerCount_;
        if (players_[static_cast<std::size_t>(candidate)].isAlive()) {
            target = candidate;
            break;
        }
    }
    if (target < 0) {
        c.aimTargetPlayer = -1;
        return;
    }
    c.aimTargetPlayer = target;
    c.lastTargetPlayer = target;
    c.aimTarget = players_[static_cast<std::size_t>(target)].position();  // snapshot
    c.aimTelegraph = c.aimTelegraphDuration;
}

void GameSession::fireCourierShot() {
    Courier& c = courier_;
    const int target = c.aimTargetPlayer;
    if (target < 0 || target >= playerCount_) {
        return;
    }
    const glm::vec2 muzzle = c.position + glm::vec2(0.0f, -c.visualHeight * 0.28f);
    glm::vec2 direction = c.aimTarget - muzzle;  // captured position, never homing
    const float length = glm::length(direction);
    direction = length > 1.0e-3f ? direction / length : glm::vec2{0.0f, -1.0f};
    EnemyShot shot;
    shot.position = muzzle;
    shot.velocity = direction * c.shotSpeed;
    shot.radius = 0.24f;
    shot.lifetime = 6.0f;
    shot.damage = c.shotDamage;
    shot.archetype = kCourierShotArchetype;
    if (enemyShots_.spawn(shot)) {
        events_.push_back({GameEventType::EnemyShot, c.position, target, 0,
                           static_cast<int>(kCourierShotArchetype)});
    }
}

void GameSession::resolveCourierDeadline() {
    Courier& c = courier_;
    if (!c.alive || c.resolved || c.elapsed < c.escapeDeadline) {
        return;
    }
    // Called after resolveCollisions(): damage accepted in the deadline step has
    // already been applied, so destruction wins over escape.
    resolveCourierEscaped();
}

void GameSession::applyCourierDamage(int damage, int owner) {
    Courier& c = courier_;
    if (!c.alive || c.resolved || !c.targetable || damage <= 0) {
        return;
    }
    c.health -= damage;
    c.hitFlash = 0.12f;
    if (owner >= 0 && owner < playerCount_) {
        players_[static_cast<std::size_t>(owner)].addDamageDealt(damage);
    }
    events_.push_back({GameEventType::EnemyHit, c.position, owner, damage, kCourierDefinitionId});
    if (c.health <= 0) {
        c.health = 0;
        resolveCourierDestroyed(owner);
    }
}

void GameSession::resolveCourierDestroyed(int owner) {
    Courier& c = courier_;
    c.resolved = true;
    c.destroyed = true;
    c.targetable = false;
    c.state = CourierState::Resolved;
    c.alive = false;
    c.resolvedAge = 0.0f;
    c.aimTelegraph = 0.0f;
    awardScore(c.scoreValue, owner);
    events_.push_back({GameEventType::CourierDestroyed, c.position, owner, c.scoreValue,
                       kCourierDefinitionId});
    retireEscortsAndShots();
    if (!c.rewardReleased) {
        c.rewardReleased = true;
        spawnCourierRewards(c.position);
    }
    encounterResolved_ = true;
}

void GameSession::resolveCourierEscaped() {
    Courier& c = courier_;
    c.resolved = true;
    c.destroyed = false;
    c.targetable = false;
    c.state = CourierState::Escaping;
    c.resolvedAge = 0.0f;
    c.aimTelegraph = 0.0f;
    events_.push_back(
        {GameEventType::CourierEscaped, c.position, -1, 0, kCourierDefinitionId});
    retireEscortsAndShots();
    encounterResolved_ = true;
}

void GameSession::retireEscortsAndShots() {
    // Surviving escorts withdraw: no destruction event, no score, no drops.
    for (std::uint32_t e = 0; e < enemies_.enemies().size(); ++e) {
        if (enemies_.enemies()[e].alive && enemies_.enemies()[e].escort) {
            removeEnemy(e);
        }
    }
    // Courier and escort bolts still in flight are safely retired.
    const CourierChapterStats* stats = config_.courier.statsForChapter(courier_.chapter);
    for (std::uint32_t s = 0; s < enemyShots_.shots().size(); ++s) {
        EnemyShot& shot = enemyShots_.shots()[s];
        if (!shot.alive) {
            continue;
        }
        bool belongs = shot.archetype == kCourierShotArchetype;
        if (!belongs && stats != nullptr) {
            for (EnemyArchetype escort : stats->escorts) {
                if (shot.archetype == static_cast<std::uint8_t>(escort)) {
                    belongs = true;
                    break;
                }
            }
        }
        if (belongs) {
            enemyShots_.retire(s);
        }
    }
}

Pickup GameSession::makeRewardPickup(PickupType type, const glm::vec2& position) {
    const PickupTuning& pt = config_.pickups;
    Pickup pickup;
    pickup.type = type;
    if (type == PickupType::WeaponBeacon) {
        pickup.weapon = randomWeapon();
    }
    pickup.position = position;
    pickup.radius = pt.pickupRadius;
    pickup.lifetime = pt.lifetime;
    pickup.fallSpeed = pt.fallSpeed;
    pickup.swayAmplitude = pt.swayAmplitude * 0.6f;
    pickup.swayFrequency = pt.swayFrequency;
    pickup.phase = nextRandom() * 6.2831853f;
    pickup.owner = -1;  // shared pickup
    pickup.fromCharity = false;
    return pickup;
}

void GameSession::spawnCourierRewards(const glm::vec2& position) {
    // Guaranteed explicit encounter reward (§3.7): one shared Weapon Beacon
    // emerges immediately, one shared Star Core follows 0.65 s later. These are
    // not random drops and never touch the wave's random-drop budget.
    pickups_.spawn(makeRewardPickup(PickupType::WeaponBeacon, position));
    const float delay = config_.courier.rewardCoreDelay;
    for (PendingReward& reward : pendingRewards_) {
        if (!reward.active) {
            reward.pickup = makeRewardPickup(PickupType::StarCore, position);
            reward.delay = delay;
            reward.active = true;
            return;
        }
    }
    // Queue full (cannot happen in practice): release the core immediately.
    pickups_.spawn(makeRewardPickup(PickupType::StarCore, position));
}

void GameSession::updatePendingRewards(float dt) {
    for (PendingReward& reward : pendingRewards_) {
        if (!reward.active) {
            continue;
        }
        reward.delay -= dt;
        if (reward.delay <= 0.0f) {
            reward.active = false;
            pickups_.spawn(reward.pickup);
        }
    }
}

void GameSession::spawnSupplyPickup(PickupType type, int deliveryIndex) {
    // Predictable open collection lanes in the upper-middle field, alternating
    // between sides so players move between deliveries.
    constexpr float kLanes[4] = {-4.5f, 4.5f, 0.0f, 2.2f};
    const float halfY = config_.tuning.playfieldHalfExtents.y;
    const glm::vec2 position{kLanes[static_cast<std::size_t>(deliveryIndex % 4)], halfY * 0.55f};
    Pickup pickup = makeRewardPickup(type, position);
    pickup.phase = static_cast<float>(deliveryIndex) * 1.3f;
    pickups_.spawn(pickup);
}

void GameSession::updateSupplyRun(float dt) {
    if (encounterKind_ != EncounterKind::SupplyRun || encounterResolved_) {
        return;
    }
    const SupplyRunConfig& run = config_.supplyRun;
    supplyRunTime_ += dt;
    const int deliveryCount = static_cast<int>(run.deliveries.size());
    for (int i = 0; i < deliveryCount && i < 30; ++i) {
        const std::uint32_t bit = std::uint32_t{1} << static_cast<unsigned>(i);
        const SupplyDelivery& delivery = run.deliveries[static_cast<std::size_t>(i)];
        if ((supplyDeliveredMask_ & bit) == 0 && supplyRunTime_ >= delivery.time) {
            supplyDeliveredMask_ |= bit;
            spawnSupplyPickup(delivery.pickup, i);
        }
    }
    constexpr std::uint32_t kCoopExtraBit = std::uint32_t{1} << 31u;
    if (playerCount_ >= 2 && (supplyDeliveredMask_ & kCoopExtraBit) == 0 &&
        supplyRunTime_ >= run.coopExtraCoreTime) {
        supplyDeliveredMask_ |= kCoopExtraBit;
        spawnSupplyPickup(PickupType::StarCore, deliveryCount);
    }
    if (supplyRunTime_ >= run.duration) {
        supplyRunTime_ = run.duration;
        encounterResolved_ = true;
    }
}

float GameSession::nextRandom() noexcept {
    // xorshift32: deterministic, allocation-free and seedable from the config.
    rngState_ ^= rngState_ << 13;
    rngState_ ^= rngState_ >> 17;
    rngState_ ^= rngState_ << 5;
    return static_cast<float>(rngState_ >> 8) * (1.0f / 16777216.0f);
}

WeaponType GameSession::randomWeapon() noexcept {
    const int roll = static_cast<int>(nextRandom() * static_cast<float>(kWeaponCount));
    return static_cast<WeaponType>(std::clamp(roll, 0, kWeaponCount - 1));
}

void GameSession::tryDropPickup(const glm::vec2& position, bool allowDrop) {
    const PickupTuning& pt = config_.pickups;
    if (!allowDrop || waveDropsRemaining_ <= 0) {
        return;
    }
    if (encounterKind_ == EncounterKind::SupplyRun && !encounterResolved_ &&
        !config_.supplyRun.allowRandomDrops) {
        return;  // the Drift Cache never generates random drops
    }
    if (nextRandom() >= pt.dropChance) {
        return;
    }
    Pickup pickup;
    pickup.position = position;
    pickup.radius = pt.pickupRadius;
    pickup.lifetime = pt.lifetime;
    pickup.fallSpeed = pt.fallSpeed;
    pickup.swayAmplitude = pt.swayAmplitude;
    pickup.swayFrequency = pt.swayFrequency;
    pickup.phase = nextRandom() * 6.2831853f;
    const bool coreAllowed = !waveCoreDropped_;
    if (coreAllowed && nextRandom() < pt.coreChance) {
        pickup.type = PickupType::StarCore;
        waveCoreDropped_ = true;
    } else {
        pickup.type = PickupType::WeaponBeacon;
        pickup.weapon = randomWeapon();
    }
    if (pickups_.spawn(pickup) >= 0) {
        --waveDropsRemaining_;
    }
}

void GameSession::spawnCharityForWave() {
    const PickupTuning& pt = config_.pickups;
    if (pt.charityBatch <= 0) {
        return;
    }
    const int required = std::min(
        config_.weapons.maxLevel, pt.charityBaseLevel + pt.charityPerWave * (wave_ - 1));
    if (required <= 0) {
        return;
    }
    for (int p = 0; p < playerCount_; ++p) {
        Player& ship = players_[static_cast<std::size_t>(p)];
        if (ship.state() == PlayerLifeState::Defeated) {
            continue;
        }
        if (ship.weapon().level >= required) {
            continue;
        }
        const int count = pt.charityBatch;
        for (int i = 0; i < count; ++i) {
            Pickup pickup;
            pickup.type = PickupType::StarCore;
            pickup.owner = p;
            pickup.fromCharity = true;
            pickup.radius = pt.pickupRadius;
            pickup.lifetime = pt.lifetime;
            pickup.fallSpeed = pt.charityFallSpeed;
            pickup.swayAmplitude = pt.swayAmplitude * 0.5f;
            pickup.swayFrequency = pt.swayFrequency;
            pickup.phase = static_cast<float>(i) * 0.9f;
            const float t = count > 1 ? static_cast<float>(i) / static_cast<float>(count - 1)
                                      : 0.5f;
            const float x = -pt.charitySpawnSpread * 0.5f + pt.charitySpawnSpread * t;
            const float y =
                pt.charityStartHeight + static_cast<float>(i / 2) * pt.charityRowSpacing;
            pickup.position = {x, y};
            pickups_.spawn(pickup);
        }
    }
}

void GameSession::updatePickups(float dt) {
    pickups_.update(dt, config_.tuning.playfieldHalfExtents);
    for (std::uint32_t i = 0; i < pickups_.pickups().size(); ++i) {
        const Pickup pickup = pickups_.pickups()[i];
        if (!pickup.alive) {
            continue;
        }
        for (int p = 0; p < playerCount_; ++p) {
            const Player& ship = players_[static_cast<std::size_t>(p)];
            if (!ship.isAlive()) {
                continue;
            }
            if (pickup.owner >= 0 && pickup.owner != p) {
                continue;  // relief drop reserved for its owner
            }
            const float reach = pickup.radius + config_.tuning.playerRadius;
            const glm::vec2 delta = ship.position() - pickup.position;
            if (glm::dot(delta, delta) > reach * reach) {
                continue;
            }
            pickups_.retire(i);
            applyPickup(p, pickup);
            break;
        }
    }
}

void GameSession::applyPickup(int playerIndex, const Pickup& pickup) {
    Player& ship = players_[static_cast<std::size_t>(playerIndex)];
    const PickupTuning& pt = config_.pickups;
    const int maxLevel = config_.weapons.maxLevel;
    int score = 0;
    bool upgraded = false;

    if (pickup.type == PickupType::StarCore) {
        const WeaponDef& def = config_.weapons.forType(ship.weapon().type);
        upgraded = ship.upgradeWeapon(def, maxLevel);
        score = pt.coreScoreBase + pt.coreScorePerLevel * ship.weapon().level;
    } else {
        const WeaponDef& def = config_.weapons.forType(pickup.weapon);
        if (ship.weapon().type == pickup.weapon) {
            // Beacon of the equipped weapon: same effect as a Star Core.
            upgraded = ship.upgradeWeapon(def, maxLevel);
        } else {
            ship.equipWeapon(def);
            events_.push_back({GameEventType::WeaponChanged, pickup.position, playerIndex,
                               static_cast<int>(pickup.weapon), ship.weapon().level});
        }
        score = def.giftScore > 0 ? def.giftScore : pt.giftScore;
    }

    ship.resetHeat();
    ship.addPickup();
    awardScore(score, playerIndex);
    events_.push_back({GameEventType::PickupCollected, pickup.position, playerIndex, score,
                       static_cast<int>(pickup.type)});
    if (upgraded) {
        events_.push_back({GameEventType::PowerUpgraded, pickup.position, playerIndex,
                           ship.weapon().level, static_cast<int>(ship.weapon().type)});
    }
    const bool atMax = ship.weapon().level >= std::min(maxLevel, config_.weapons.forType(
                                                                         ship.weapon().type)
                                                                         .maxLevel());
    if (atMax && !maxPowerAwarded_[static_cast<std::size_t>(playerIndex)]) {
        maxPowerAwarded_[static_cast<std::size_t>(playerIndex)] = true;
        awardScore(pt.maxPowerBonus, playerIndex);
        events_.push_back({GameEventType::MaxPowerReached, pickup.position, playerIndex,
                           pt.maxPowerBonus, static_cast<int>(ship.weapon().type)});
    }
}

void GameSession::checkWaveCleared() {
    // The bonus encounter must be resolved (courier destroyed/escaped, or the
    // Drift Cache interval finished) before the wave can clear.
    if (waveState_ != WaveState::Clearing || enemies_.activeCount() != 0 ||
        !encounterResolved_) {
        return;
    }
    waveState_ = WaveState::Intermission;
    intermissionTimer_ = config_.wave.clearDelay;
    enemyShots_.clear();
    // Remaining rocks are safely retired before the next combat encounter;
    // retirement grants no score, pickups or destruction credit.
    hazards_.clear();
    hazardSpawnAccumulator_ = 0.0f;
    if (config_.wave.clearBonus > 0) {
        awardScore(config_.wave.clearBonus, -1);
    }
    events_.push_back({GameEventType::WaveCompleted, {0.0f, 0.0f}, -1,
                       config_.wave.clearBonus, 0});
}

// --- Phase 6d-2C: optional Keldrax Sentry ----------------------------------

void GameSession::deploySentinels() {
    const SentinelConfig& sentry = config_.sentinel;
    const int chapter = campaignChapterForWave(wave_);
    const int limit = sentinelChapterLimit(chapter);
    if (limit <= 0 || !sentry.chapterAllowed(chapter) || encounterKind_ != EncounterKind::None) {
        return;  // chapters 1–3/5 and bonus encounters never deploy Sentinels
    }
    if (!sentry.definitionEnabled) {
        return;  // no authored Sentinel script: nothing to fall back from
    }

    sentinelEliteCount_ = 0;
    const float halfWidth = config_.tuning.playfieldHalfExtents.x;
    const float halfHeight = config_.tuning.playfieldHalfExtents.y;
    const EnemyTuning& tuning = config_.enemies.forArchetype(EnemyArchetype::Sentinel);
    const float coop = playerCount_ >= 2 ? sentry.coopHealthScale : 1.0f;
    // §4.3's chapter table is the Sentinel's progression multiplier; the
    // generic per-wave multiplier is deliberately not compounded on top.
    const float chapterHealth = sentinelChapterHealthMultiplier(chapter);

    for (int slot = 0; slot < limit; ++slot) {
        const float anchorX = limit == 1 ? 0.0f
                              : limit == 2 ? (slot == 0 ? -halfWidth * 0.34f : halfWidth * 0.34f)
                                           : (slot - 1) * halfWidth * 0.44f;
        // Chapter 4 is the stationary introduction; chapter 6 mixes a patrol
        // with the stationary model and chapters 8+ use patrol positions.
        const bool patrol = chapter >= 6 && (slot == 0 || chapter >= 8);
        if (!config_.featuresSentinel || !sentry.active()) {
            spawnSentinelFallback(patrol);
            continue;
        }

        const bool elite = sentry.eliteEligible && nextRandom() < sentry.eliteChance &&
                           sentinelEliteCount_ < sentry.eliteLimitPerWave;
        if (elite) {
            ++sentinelEliteCount_;
        }
        Enemy enemy{};
        enemy.archetype = EnemyArchetype::Sentinel;
        enemy.position = {anchorX, halfHeight + 0.8f};
        enemy.velocity = {0.0f, 0.0f};
        enemy.radius = tuning.radius;
        enemy.fireInterval = sentry.burst.cycleDuration;
        enemy.fireCooldown = 0.0f;
        enemy.maxHealth = std::max(
            1, static_cast<int>(std::lround(static_cast<float>(sentry.baseHp) * chapterHealth *
                                            coop * (elite ? 1.75f : 1.0f))));
        enemy.health = enemy.maxHealth;
        enemy.scoreValue = std::max(
            0, static_cast<int>(std::lround(static_cast<float>(sentry.baseScore) *
                                            (elite ? 2.0f : 1.0f))));
        enemy.formationSlot = -1;
        enemy.alive = true;
        enemy.salvageEligible = sentry.salvageEligible;
        enemy.sentinelState = SentinelState::Entering;
        enemy.armorAngle = -90.0f;  // plate initially faces the incoming fire (down)
        enemy.anchorY = halfHeight * 0.50f;  // 25% from the top edge
        enemy.patrolCenterX = anchorX;
        enemy.patrol = patrol;
        enemy.elite = elite;
        enemy.fireRateScale = elite ? 1.12f : 1.0f;
        enemy.cycleTimer = 1.20f;
        if (enemies_.spawn(enemy) < 0) {
            if (elite) {
                --sentinelEliteCount_;
            }
        }
    }
}

void GameSession::spawnSentinelFallback(bool patrol) {
    // A disabled feature substitutes the requested role with an ordinary enemy
    // using its own statistics and score (§4.8).
    FormationSpec fallback{};
    fallback.time = waveTime_;
    fallback.archetype = patrol ? EnemyArchetype::Weaver : EnemyArchetype::Lancer;
    fallback.shape = FormationShape::Line;
    fallback.count = 1;
    fallback.spacing = 0.0f;
    fallback.origin = {0.0f, config_.tuning.playfieldHalfExtents.y + 0.8f};
    fallback.swayAmplitude = 0.0f;
    fallback.swayFrequency = 0.0f;
    spawnFormation(fallback);
}

int GameSession::chooseSentinelTarget(const Enemy& enemy) const noexcept {
    std::array<int, kMaxPlayers> alive{};
    int count = 0;
    for (int i = 0; i < playerCount_; ++i) {
        if (players_[static_cast<std::size_t>(i)].isAlive()) {
            alive[static_cast<std::size_t>(count++)] = i;
        }
    }
    if (count == 0) {
        return -1;
    }
    if (config_.sentinel.burst.alternateCoopTargets && count > 1 && enemy.aimTarget >= 0) {
        for (int i = 0; i < count; ++i) {
            if (alive[static_cast<std::size_t>(i)] == enemy.aimTarget) {
                return alive[static_cast<std::size_t>((i + 1) % count)];
            }
        }
    }
    return alive[0];
}

bool GameSession::sentinelShotSlotsAvailable() const noexcept {
    return enemyShots_.activeCount() + 3u <= enemyShots_.capacity();
}

void GameSession::fireSentinelShot(Enemy& enemy) {
    const EnemyTuning& tuning = config_.enemies.forArchetype(EnemyArchetype::Sentinel);
    const glm::vec2 muzzle = enemy.position + glm::vec2{0.0f, -config_.sentinel.visualHeight * 0.28f};
    const glm::vec2 toward = enemy.aimPoint - muzzle;
    const float length = glm::length(toward);
    const glm::vec2 direction = length > 1.0e-3f ? toward / length : glm::vec2{0.0f, -1.0f};
    EnemyShot shot{};
    shot.position = muzzle;
    shot.velocity = direction * config_.sentinel.burst.projectileSpeed;
    shot.radius = 0.26f;
    shot.lifetime = 6.0f;
    shot.damage = tuning.projectileDamage;
    shot.archetype = static_cast<std::uint8_t>(EnemyArchetype::Sentinel);
    if (enemyShots_.spawn(shot)) {
        events_.push_back({GameEventType::EnemyShot, enemy.position, enemy.aimTarget, 0,
                           static_cast<int>(EnemyArchetype::Sentinel)});
    }
}

void GameSession::updateSentinelAttack(Enemy& enemy, float dt) {
    const SentinelBurstConfig& burst = config_.sentinel.burst;
    if (enemy.ventRemaining > 0.0f) {
        enemy.sentinelState = SentinelState::Venting;
        return;
    }
    if (enemy.burstRemaining > 0) {
        enemy.sentinelState = SentinelState::Bursting;
        enemy.burstTimer -= dt;
        if (enemy.burstTimer > 0.0f) {
            return;
        }
        // A burst is committed only when all three shot slots are free; an
        // unavailable budget delays the shot without an invisible replacement.
        if (!sentinelShotSlotsAvailable()) {
            enemy.burstTimer = 0.0f;
            return;
        }
        fireSentinelShot(enemy);
        --enemy.burstRemaining;
        if (enemy.burstRemaining > 0) {
            enemy.burstTimer = burst.shotSpacing;
        } else {
            enemy.ventRemaining = config_.sentinel.armor.ventDuration;
            enemy.sentinelState = SentinelState::Venting;
            events_.push_back({GameEventType::SentinelArmorExposed, enemy.position, -1,
                               static_cast<int>(std::lround(enemy.ventRemaining * 1000.0f)),
                               kSentinelDefinitionId});
        }
        return;
    }
    if (enemy.sentinelState == SentinelState::Aiming) {
        enemy.burstTimer -= dt;
        if (enemy.burstTimer <= 0.0f) {
            if (sentinelShotSlotsAvailable()) {
                enemy.burstRemaining = burst.shotCount;
                enemy.burstTimer = 0.0f;
                enemy.sentinelState = SentinelState::Bursting;
            } else {
                enemy.burstTimer = 0.0f;  // hold the telegraph until slots free up
            }
        }
        return;
    }

    enemy.cycleTimer -= dt;
    if (enemy.cycleTimer <= 0.0f) {
        const int target = chooseSentinelTarget(enemy);
        if (target < 0) {
            enemy.cycleTimer = 0.25f;  // no valid player: retry next tick window
            return;
        }
        enemy.aimTarget = target;
        enemy.aimPoint = burst.snapshotAim ? players_[static_cast<std::size_t>(target)].position()
                                           : players_[static_cast<std::size_t>(target)].position();
        enemy.burstTimer = burst.telegraphDuration;  // elite never shortens the warning
        enemy.sentinelState = SentinelState::Aiming;
        events_.push_back({GameEventType::SentinelBurstCharging, enemy.position, target,
                           static_cast<int>(std::lround(burst.telegraphDuration * 1000.0f)),
                           kSentinelDefinitionId});
    }
}

void GameSession::updateSentinel(Enemy& enemy, float dt) {
    const SentinelConfig& sentry = config_.sentinel;
    const glm::vec2 previous = enemy.position;
    enemy.age += dt;
    enemy.hitFlash = std::max(0.0f, enemy.hitFlash - dt);
    enemy.protectionSoundCooldown = std::max(0.0f, enemy.protectionSoundCooldown - dt);

    if (enemy.withdrawRequested && enemy.sentinelState != SentinelState::Withdrawing) {
        enemy.sentinelState = SentinelState::Withdrawing;
        enemy.burstRemaining = 0;
        enemy.ventRemaining = 0.0f;
    }

    const bool charging = enemy.sentinelState == SentinelState::Aiming;
    const bool holding = enemy.sentinelState == SentinelState::Bursting ||
                         enemy.sentinelState == SentinelState::Venting;
    if (!holding) {
        const float rate = charging ? 0.25f : 1.0f;
        enemy.armorAngle = std::fmod(
            enemy.armorAngle + sentry.armor.rotationSpeed * rate * dt + 360.0f, 360.0f);
    }

    const float speedScale = enemy.elite ? 1.08f : 1.0f;
    switch (enemy.sentinelState) {
        case SentinelState::Entering:
            enemy.position.y -= sentry.entrySpeed * speedScale * dt;
            if (enemy.position.y <= enemy.anchorY) {
                enemy.position.y = enemy.anchorY;
                enemy.sentinelState = enemy.patrol ? SentinelState::Patrolling
                                                   : SentinelState::Anchored;
            }
            break;
        case SentinelState::Anchored:
            enemy.position.y = enemy.anchorY;
            enemy.position.x = enemy.patrolCenterX;
            break;
        case SentinelState::Patrolling:
            enemy.patrolPhase += (sentry.patrolSpeed * speedScale /
                                  std::max(0.01f, sentry.patrolHalfWidth)) * dt;
            enemy.position.x =
                enemy.patrolCenterX + sentry.patrolHalfWidth * std::sin(enemy.patrolPhase);
            enemy.position.y = enemy.anchorY;  // never descends into the lower half
            break;
        case SentinelState::Withdrawing:
            enemy.position.y += sentry.entrySpeed * speedScale * dt;
            break;
        case SentinelState::Aiming:
        case SentinelState::Bursting:
        case SentinelState::Venting:
            break;
    }
    enemy.velocity = dt > 0.0f ? (enemy.position - previous) / dt : glm::vec2{0.0f, 0.0f};

    if (enemy.ventRemaining > 0.0f) {
        enemy.ventRemaining = std::max(0.0f, enemy.ventRemaining - dt);
        if (enemy.ventRemaining <= 0.0f) {
            enemy.sentinelState = enemy.patrol ? SentinelState::Patrolling
                                               : SentinelState::Anchored;
            enemy.cycleTimer = std::max(
                0.0f, sentry.burst.cycleDuration / enemy.fireRateScale -
                          sentry.burst.telegraphDuration -
                          sentry.burst.shotSpacing *
                              static_cast<float>(sentry.burst.shotCount - 1) -
                          sentry.armor.ventDuration);
        }
    }

    if (enemy.withdrawRequested) {
        if (enemy.position.y > config_.tuning.playfieldHalfExtents.y + 1.5f) {
            for (std::uint32_t index = 0; index < enemies_.enemies().size(); ++index) {
                if (&enemies_.enemies()[index] == &enemy) {
                    removeEnemy(index);
                    break;
                }
            }
        }
        return;
    }
    // The charge cycle starts only after the Sentry has reached its anchor.
    if (enemy.sentinelState != SentinelState::Entering) {
        updateSentinelAttack(enemy, dt);
    }
}

bool GameSession::sentinelArcCovers(const Enemy& enemy, const glm::vec2& origin) const noexcept {
    if (enemy.ventRemaining > 0.0f) {
        return false;
    }
    const glm::vec2 incoming = origin - enemy.position;
    if (glm::dot(incoming, incoming) < 1.0e-4f) {
        return false;  // no meaningful direction for a splash originating at the core
    }
    const float angle = glm::degrees(std::atan2(incoming.y, incoming.x));
    float difference = std::fmod(angle - enemy.armorAngle + 540.0f, 360.0f) - 180.0f;
    difference = std::abs(difference);
    return difference <= config_.sentinel.armor.arcDegrees * 0.5f;
}

float GameSession::sentinelDamageMultiplier(ShotVisual visual, int damagePath,
                                            bool blocked) const noexcept {
    if (!blocked) {
        return 1;
    }
    const SentinelArmorConfig& armor = config_.sentinel.armor;
    if (damagePath == 1) {
        return visual == ShotVisual::Mortar ? armor.mortarSplashMultiplier
                                            : armor.protectedDamageMultiplier;
    }
    if (damagePath == 2) {
        return visual == ShotVisual::Arc ? armor.arcChainMultiplier
                                         : armor.protectedDamageMultiplier;
    }
    return visual == ShotVisual::Lance ? armor.prismDamageMultiplier
                                       : armor.protectedDamageMultiplier;
}

void GameSession::update(float dt, const std::array<input::PlayerInput, kMaxPlayers>& inputs) {
    if (state_ != SessionState::Playing || dt <= 0.0f) {
        return;
    }
    dt = std::min(dt, 0.1f);

    for (int index = 0; index < playerCount_; ++index) {
        updatePlayer(index, inputs[static_cast<std::size_t>(index)], dt);
    }

    projectiles_.update(dt, config_.tuning.playfieldHalfExtents);
    updateWave(dt);
    updateEnemies(dt);
    updateHazards(dt);
    updateCourier(dt);
    updateSupplyRun(dt);
    updatePendingRewards(dt);
    updateEnemyShots(dt);
    updatePickups(dt);
    resolveCollisions();
    // Deadline arbitration runs after collisions: damage accepted in the
    // deadline step wins over escape (§3.7).
    resolveCourierDeadline();
    checkWaveCleared();

    ++tickCount_;
}

}  // namespace cw::gameplay
