#include "gameplay/GameSession.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace cw::gameplay {

void GameSession::initialize(const GameplayConfig& config, int playerCount) {
    config_ = config;
    playerCount_ = std::clamp(playerCount, 1, kMaxPlayers);
    projectiles_.initialize(static_cast<std::uint32_t>(config_.tuning.projectilePoolCapacity));
    enemies_.initialize(static_cast<std::uint32_t>(config_.tuning.enemyPoolCapacity));
    enemyShots_.initialize(static_cast<std::uint32_t>(config_.tuning.enemyShotPoolCapacity));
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
    for (FormationRuntime& formation : formations_) {
        formation = FormationRuntime{};
    }
    events_.clear();

    wave_ = 1;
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

    // The ship was destroyed: consume one shared life.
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
        ship.consumeFire();

        Projectile shot;
        shot.position = ship.position() + glm::vec2(0.0f, 0.85f);
        shot.velocity = glm::vec2(0.0f, ship.weapon().projectileSpeed);
        shot.radius = config_.tuning.projectileRadius;
        shot.lifetime = config_.tuning.projectileLifetime;
        shot.damage = static_cast<int>(std::lround(ship.currentDamage()));
        shot.owner = index;
        if (projectiles_.spawn(shot)) {
            events_.push_back({GameEventType::PlayerShot, shot.position, index, shot.damage, 0});
        }
    }
}

// --- Wave director -----------------------------------------------------------

void GameSession::updateWave(float dt) {
    if (waveState_ == WaveState::Spawning) {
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
            events_.push_back({GameEventType::WaveStarted, {0.0f, 0.0f}, -1, wave_, 0});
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
    auto spawnShot = [&](const glm::vec2& direction) {
        EnemyShot shot;
        shot.position = enemy.position + direction * (enemy.radius * 0.7f);
        shot.velocity = direction * tuning.projectileSpeed;
        shot.radius = 0.26f;
        shot.lifetime = 6.0f;
        shot.damage = tuning.projectileDamage;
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
            // Straight drop: predictable, easy to dodge.
            spawnShot({0.0f, -1.0f});
            break;
        case EnemyArchetype::Weaver:
            // Single aimed shot at the nearest active ship.
            spawnShot(aim);
            break;
        case EnemyArchetype::Lancer: {
            // Three-way spread around the aimed direction.
            const float baseAngle = std::atan2(aim.y, aim.x);
            constexpr float kSpread = 0.26f;
            for (int k = -1; k <= 1; ++k) {
                const float angle = baseAngle + static_cast<float>(k) * kSpread;
                spawnShot({std::cos(angle), std::sin(angle)});
            }
            break;
        }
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
    // 1. Player projectiles vs enemies.
    for (std::uint32_t p = 0; p < projectiles_.projectiles().size(); ++p) {
        const Projectile& shot = projectiles_.projectiles()[p];
        if (!shot.alive) {
            continue;
        }
        for (std::uint32_t e = 0; e < enemies_.enemies().size(); ++e) {
            Enemy& enemy = enemies_.enemies()[e];
            if (!enemy.alive) {
                continue;
            }
            const float reach = shot.radius + enemy.radius;
            const glm::vec2 delta = enemy.position - shot.position;
            if (glm::dot(delta, delta) > reach * reach) {
                continue;
            }

            const int damage = shot.damage;
            const int owner = shot.owner;
            projectiles_.retire(p);
            enemy.health -= damage;
            enemy.hitFlash = 0.12f;
            if (owner >= 0 && owner < playerCount_) {
                players_[static_cast<std::size_t>(owner)].addDamageDealt(damage);
            }
            events_.push_back({GameEventType::EnemyHit, enemy.position, owner, damage,
                               static_cast<int>(enemy.archetype)});

            if (enemy.health <= 0) {
                const glm::vec2 deathPosition = enemy.position;
                const int scoreValue = enemy.scoreValue;
                const int archetype = static_cast<int>(enemy.archetype);
                removeEnemy(e);
                awardScore(scoreValue, owner);
                events_.push_back(
                    {GameEventType::EnemyDestroyed, deathPosition, owner, scoreValue, archetype});
            }
            break;  // a projectile hits at most one enemy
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
}

void GameSession::checkWaveCleared() {
    if (waveState_ != WaveState::Clearing || enemies_.activeCount() != 0) {
        return;
    }
    waveState_ = WaveState::Intermission;
    intermissionTimer_ = config_.wave.clearDelay;
    enemyShots_.clear();
    if (config_.wave.clearBonus > 0) {
        awardScore(config_.wave.clearBonus, -1);
    }
    events_.push_back({GameEventType::WaveCompleted, {0.0f, 0.0f}, -1,
                       config_.wave.clearBonus, 0});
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
    updateEnemyShots(dt);
    resolveCollisions();
    checkWaveCleared();

    ++tickCount_;
}

}  // namespace cw::gameplay
