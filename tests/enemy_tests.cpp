#include <gtest/gtest.h>

#include "gameplay/Enemy.h"
#include "gameplay/GameSession.h"
#include "gameplay/GameplayConfig.h"
#include "gameplay/Wave.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

using namespace cw::gameplay;
using cw::input::PlayerInput;

namespace {

constexpr float kDt = 1.0f / 60.0f;

using Inputs = std::array<PlayerInput, GameSession::kMaxPlayers>;

void step(GameSession& session, const Inputs& inputs, int frames) {
    for (int i = 0; i < frames; ++i) {
        session.update(kDt, inputs);
    }
}

/// Config with no invulnerability windows and an empty wave, so each test can
/// add exactly the formation it needs.
GameplayConfig baseConfig() {
    GameplayConfig config = GameplayConfig::defaults();
    config.rules.initialInvulnerability = 0.0f;
    config.rules.respawnInvulnerability = 0.0f;
    config.wave.formations.clear();
    return config;
}

FormationSpec lineFormation(EnemyArchetype archetype, int count, glm::vec2 origin,
                            float spacing = 1.5f) {
    FormationSpec spec;
    spec.time = 0.0f;
    spec.archetype = archetype;
    spec.shape = FormationShape::Line;
    spec.count = count;
    spec.origin = origin;
    spec.spacing = spacing;
    spec.swayAmplitude = 0.0f;
    spec.swayFrequency = 0.0f;
    return spec;
}

bool hasEvent(const GameSession& session, GameEventType type) {
    for (const GameEvent& event : session.events()) {
        if (event.type == type) {
            return true;
        }
    }
    return false;
}

const GameEvent* findEvent(const GameSession& session, GameEventType type) {
    for (const GameEvent& event : session.events()) {
        if (event.type == type) {
            return &event;
        }
    }
    return nullptr;
}

int countEvents(const GameSession& session, GameEventType type) {
    int count = 0;
    for (const GameEvent& event : session.events()) {
        if (event.type == type) {
            ++count;
        }
    }
    return count;
}

}  // namespace

// --- Formations and config ---------------------------------------------------

TEST(Wave, FormationOffsetsMatchShapes) {
    const std::vector<glm::vec2> line = formationOffsets(FormationShape::Line, 3, 2.0f);
    ASSERT_EQ(line.size(), 3u);
    EXPECT_FLOAT_EQ(line[0].x, -2.0f);
    EXPECT_FLOAT_EQ(line[1].x, 0.0f);
    EXPECT_FLOAT_EQ(line[2].x, 2.0f);
    for (const glm::vec2& offset : line) {
        EXPECT_FLOAT_EQ(offset.y, 0.0f);
    }

    const std::vector<glm::vec2> vee = formationOffsets(FormationShape::V, 5, 1.0f);
    ASSERT_EQ(vee.size(), 5u);
    EXPECT_FLOAT_EQ(vee[0].x, 0.0f);
    EXPECT_FLOAT_EQ(vee[0].y, 0.0f);
    EXPECT_FLOAT_EQ(vee[1].x, -1.0f);
    EXPECT_FLOAT_EQ(vee[2].x, 1.0f);
    EXPECT_FLOAT_EQ(vee[1].y, vee[2].y);
    EXPECT_FLOAT_EQ(vee[3].x, -2.0f);
    EXPECT_FLOAT_EQ(vee[4].x, 2.0f);
    EXPECT_GT(vee[3].y, vee[1].y);  // wings trail behind the leader

    const std::vector<glm::vec2> arc = formationOffsets(FormationShape::Arc, 3, 2.0f);
    ASSERT_EQ(arc.size(), 3u);
    EXPECT_FLOAT_EQ(arc[1].x, 0.0f);
    EXPECT_FLOAT_EQ(arc[1].y, 0.0f);
    EXPECT_FLOAT_EQ(arc[0].x, -2.0f);
    EXPECT_FLOAT_EQ(arc[2].x, 2.0f);
    EXPECT_LT(arc[0].y, 0.0f);  // arc edges curve downward
    EXPECT_FLOAT_EQ(arc[0].y, arc[2].y);

    // Count is clamped to at least one slot.
    EXPECT_EQ(formationOffsets(FormationShape::Line, 0, 1.0f).size(), 1u);
}

TEST(GameplayConfig, DefaultsIncludeEnemyTuningsAndWaveScript) {
    const GameplayConfig config = GameplayConfig::defaults();
    EXPECT_EQ(config.enemies.drone.health, 20);
    EXPECT_EQ(config.enemies.drone.score, 100);
    EXPECT_EQ(config.enemies.weaver.score, 150);
    EXPECT_EQ(config.enemies.lancer.health, 90);
    EXPECT_EQ(config.enemies.lancer.score, 300);
    ASSERT_EQ(config.wave.formations.size(), 3u);
    EXPECT_EQ(config.wave.formations[0].archetype, EnemyArchetype::Drone);
    EXPECT_EQ(config.wave.formations[0].shape, FormationShape::V);
    EXPECT_EQ(config.wave.formations[1].archetype, EnemyArchetype::Weaver);
    EXPECT_EQ(config.wave.formations[2].archetype, EnemyArchetype::Lancer);
    EXPECT_EQ(config.wave.clearBonus, 250);
    EXPECT_EQ(config.tuning.enemyCollisionDamage, 30);
}

TEST(GameplayConfig, LoadsEnemyAndWaveSections) {
    const std::string json = R"({
      "tuning": {"enemyPoolCapacity": 64, "enemyCollisionDamage": 45},
      "enemies": {
        "drone": {"health": 25, "score": 120, "speed": 3.0},
        "lancer": {"fireInterval": 1.5, "projectileDamage": 20}
      },
      "wave": {
        "clearDelay": 1.5,
        "clearBonus": 400,
        "healthScalePerWave": 0.25,
        "formations": [
          {"time": 1.0, "archetype": "weaver", "shape": "arc", "count": 3,
           "origin": [2.0, 9.0], "spacing": 2.0, "swayAmplitude": 1.5, "swayFrequency": 1.2}
        ]
      }
    })";
    GameplayConfig config;
    std::string error;
    ASSERT_TRUE(GameplayConfig::loadFromJson(json, &config, &error)) << error;
    EXPECT_EQ(config.tuning.enemyPoolCapacity, 64);
    EXPECT_EQ(config.tuning.enemyCollisionDamage, 45);
    EXPECT_EQ(config.enemies.drone.health, 25);
    EXPECT_EQ(config.enemies.drone.score, 120);
    EXPECT_FLOAT_EQ(config.enemies.drone.speed, 3.0f);
    EXPECT_FLOAT_EQ(config.enemies.drone.radius, 0.55f);  // untouched default
    EXPECT_FLOAT_EQ(config.enemies.lancer.fireInterval, 1.5f);
    EXPECT_EQ(config.enemies.lancer.projectileDamage, 20);
    EXPECT_EQ(config.enemies.lancer.health, 90);
    EXPECT_FLOAT_EQ(config.wave.clearDelay, 1.5f);
    EXPECT_EQ(config.wave.clearBonus, 400);
    EXPECT_FLOAT_EQ(config.wave.healthScalePerWave, 0.25f);
    ASSERT_EQ(config.wave.formations.size(), 1u);
    const FormationSpec& spec = config.wave.formations[0];
    EXPECT_FLOAT_EQ(spec.time, 1.0f);
    EXPECT_EQ(spec.archetype, EnemyArchetype::Weaver);
    EXPECT_EQ(spec.shape, FormationShape::Arc);
    EXPECT_EQ(spec.count, 3);
    EXPECT_FLOAT_EQ(spec.origin.x, 2.0f);
    EXPECT_FLOAT_EQ(spec.origin.y, 9.0f);
    EXPECT_FLOAT_EQ(spec.spacing, 2.0f);
    EXPECT_FLOAT_EQ(spec.swayAmplitude, 1.5f);
    EXPECT_FLOAT_EQ(spec.swayFrequency, 1.2f);

    // Bad enemy/wave data is rejected.
    error.clear();
    EXPECT_FALSE(GameplayConfig::loadFromJson(R"({"enemies": {"drone": {"health": "lots"}}})",
                                              &config, &error));
    EXPECT_FALSE(error.empty());
    error.clear();
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"wave": {"formations": [{"archetype": "boss"}]}})", &config, &error));
    EXPECT_FALSE(error.empty());
    error.clear();
    EXPECT_FALSE(GameplayConfig::loadFromJson(R"({"wave": {"formations": "nope"}})", &config,
                                              &error));
    EXPECT_FALSE(error.empty());
    error.clear();
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"wave": {"formations": [{"archetype": "drone", "shape": "spiral"}]}})", &config,
        &error));
    EXPECT_FALSE(error.empty());
}

// --- Wave spawning -----------------------------------------------------------

TEST(GameSession, WaveSpawnsFormationsOnSchedule) {
    GameplayConfig config = baseConfig();
    config.enemies.drone.speed = 0.0f;
    FormationSpec spec = lineFormation(EnemyArchetype::Drone, 3, {0.0f, 8.0f}, 1.5f);
    spec.shape = FormationShape::V;
    spec.time = 0.5f;
    config.wave.formations.push_back(spec);

    GameSession session;
    session.initialize(config, 1);
    EXPECT_EQ(session.wave(), 1);
    EXPECT_EQ(session.waveState(), WaveState::Spawning);
    EXPECT_EQ(session.pendingFormations(), 1);
    EXPECT_EQ(session.enemiesRemaining(), 0u);
    EXPECT_TRUE(hasEvent(session, GameEventType::WaveStarted));
    session.clearEvents();

    Inputs idle{};
    step(session, idle, 29);  // 0.483 s < 0.5 s
    EXPECT_EQ(session.enemiesRemaining(), 0u);
    EXPECT_EQ(session.pendingFormations(), 1);
    EXPECT_EQ(session.waveState(), WaveState::Spawning);

    step(session, idle, 1);  // 0.5 s: formation spawns
    EXPECT_EQ(session.enemiesRemaining(), 3u);
    EXPECT_EQ(session.pendingFormations(), 0);
    EXPECT_EQ(session.waveState(), WaveState::Clearing);
    EXPECT_FALSE(hasEvent(session, GameEventType::WaveCompleted));

    const std::vector<glm::vec2> expected = formationOffsets(FormationShape::V, 3, 1.5f);
    int checked = 0;
    int formationSlot = -1;
    for (const Enemy& enemy : session.enemies().enemies()) {
        if (!enemy.alive) {
            continue;
        }
        EXPECT_EQ(enemy.archetype, EnemyArchetype::Drone);
        EXPECT_EQ(enemy.health, 20);
        EXPECT_EQ(enemy.maxHealth, 20);
        EXPECT_EQ(enemy.scoreValue, 100);
        EXPECT_GE(enemy.slot, 0);
        EXPECT_LT(enemy.slot, 3);
        EXPECT_NEAR(enemy.position.x, expected[static_cast<std::size_t>(enemy.slot)].x, 1.0e-4f);
        EXPECT_NEAR(enemy.position.y, 8.0f + expected[static_cast<std::size_t>(enemy.slot)].y,
                    1.0e-4f);
        if (formationSlot < 0) {
            formationSlot = enemy.formationSlot;
        }
        EXPECT_EQ(enemy.formationSlot, formationSlot);
        ++checked;
    }
    EXPECT_EQ(checked, 3);
}

// --- Archetype behaviour -----------------------------------------------------

TEST(GameSession, DroneFiresStraightDown) {
    GameplayConfig config = baseConfig();
    config.enemies.drone.speed = 0.0f;
    config.enemies.drone.fireInterval = 0.05f;
    config.enemies.drone.projectileSpeed = 8.0f;
    config.enemies.drone.projectileDamage = 10;
    config.wave.formations.push_back(lineFormation(EnemyArchetype::Drone, 1, {0.0f, 4.0f}));

    GameSession session;
    session.initialize(config, 1);
    Inputs idle{};
    step(session, idle, 10);

    ASSERT_GT(session.enemyShots().activeCount(), 0u);
    bool checkedShot = false;
    for (const EnemyShot& shot : session.enemyShots().shots()) {
        if (!shot.alive) {
            continue;
        }
        EXPECT_FLOAT_EQ(shot.velocity.x, 0.0f);
        EXPECT_LT(shot.velocity.y, 0.0f);
        EXPECT_FLOAT_EQ(shot.velocity.y, -8.0f);
        EXPECT_EQ(shot.damage, 10);
        EXPECT_LT(shot.position.y, 4.0f);
        EXPECT_EQ(static_cast<int>(shot.archetype), static_cast<int>(EnemyArchetype::Drone));
        checkedShot = true;
        break;
    }
    EXPECT_TRUE(checkedShot);

    const GameEvent* fired = findEvent(session, GameEventType::EnemyShot);
    ASSERT_NE(fired, nullptr);
    EXPECT_EQ(fired->archetype, static_cast<int>(EnemyArchetype::Drone));
}

TEST(GameSession, WeaverWeavesAndFiresAimedAtNearestPlayer) {
    GameplayConfig config = baseConfig();
    config.tuning.spawnP1 = {0.0f, -6.0f};
    config.enemies.weaver.speed = 1.0f;
    config.enemies.weaver.fireInterval = 0.05f;
    config.enemies.weaver.projectileSpeed = 9.0f;
    config.enemies.weaver.swayFrequency = 2.0f;
    config.wave.formations.push_back(lineFormation(EnemyArchetype::Weaver, 1, {0.0f, 4.0f}));

    GameSession session;
    session.initialize(config, 1);
    Inputs idle{};
    float minX = 100.0f;
    float maxX = -100.0f;
    bool sawAimedShot = false;
    for (int frame = 0; frame < 120; ++frame) {
        session.update(kDt, idle);
        const Enemy* enemy = nullptr;
        for (const Enemy& candidate : session.enemies().enemies()) {
            if (candidate.alive) {
                enemy = &candidate;
                break;
            }
        }
        if (enemy != nullptr) {
            minX = std::min(minX, enemy->position.x);
            maxX = std::max(maxX, enemy->position.x);
        }
        for (const GameEvent& event : session.events()) {
            if (event.type != GameEventType::EnemyShot) {
                continue;
            }
            const glm::vec2 toPlayer = session.player(0).position() - event.position;
            const float length = glm::length(toPlayer);
            if (length < 1.0e-3f) {
                continue;
            }
            const glm::vec2 expectedDirection = toPlayer / length;
            for (const EnemyShot& shot : session.enemyShots().shots()) {
                if (!shot.alive) {
                    continue;
                }
                const float shotSpeed = glm::length(shot.velocity);
                if (shotSpeed < 1.0e-3f) {
                    continue;
                }
                EXPECT_EQ(static_cast<int>(shot.archetype),
                          static_cast<int>(EnemyArchetype::Weaver));
                if (glm::dot(shot.velocity / shotSpeed, expectedDirection) > 0.999f) {
                    sawAimedShot = true;
                }
            }
        }
        session.clearEvents();
    }
    EXPECT_TRUE(sawAimedShot);
    EXPECT_GT(maxX - minX, 0.5f);  // the Weaver weaves horizontally
}

TEST(GameSession, LancerFiresThreeWaySpread) {
    GameplayConfig config = baseConfig();
    config.tuning.spawnP1 = {0.0f, -6.0f};
    config.enemies.lancer.speed = 0.0f;
    config.enemies.lancer.fireInterval = 0.05f;
    config.enemies.lancer.projectileSpeed = 9.0f;
    config.enemies.lancer.projectileDamage = 15;
    config.wave.formations.push_back(lineFormation(EnemyArchetype::Lancer, 1, {0.0f, 4.0f}));

    GameSession session;
    session.initialize(config, 1);
    Inputs idle{};
    bool volleyFired = false;
    for (int frame = 0; frame < 30; ++frame) {
        session.update(kDt, idle);
        if (countEvents(session, GameEventType::EnemyShot) >= 3) {
            volleyFired = true;
            break;
        }
        session.clearEvents();
    }
    ASSERT_TRUE(volleyFired);
    ASSERT_EQ(session.enemyShots().activeCount(), 3u);

    int left = 0;
    int center = 0;
    int right = 0;
    for (const EnemyShot& shot : session.enemyShots().shots()) {
        if (!shot.alive) {
            continue;
        }
        EXPECT_NEAR(glm::length(shot.velocity), 9.0f, 1.0e-3f);
        EXPECT_EQ(shot.damage, 15);
        EXPECT_LT(shot.velocity.y, 0.0f);
        EXPECT_EQ(static_cast<int>(shot.archetype), static_cast<int>(EnemyArchetype::Lancer));
        if (shot.velocity.x < -0.5f) {
            ++left;
        } else if (shot.velocity.x > 0.5f) {
            ++right;
        } else {
            ++center;
            EXPECT_NEAR(shot.velocity.x, 0.0f, 1.0e-3f);
        }
    }
    EXPECT_EQ(left, 1);
    EXPECT_EQ(center, 1);
    EXPECT_EQ(right, 1);
    EXPECT_EQ(countEvents(session, GameEventType::EnemyShot), 3);
}

// --- Collision and destruction -----------------------------------------------

TEST(GameSession, PlayerProjectileDamagesDestroysEnemyAndAwardsScore) {
    GameplayConfig config = baseConfig();
    config.enemies.drone.speed = 0.0f;
    config.enemies.drone.health = 20;
    config.enemies.drone.score = 100;
    config.enemies.drone.fireInterval = 100.0f;  // no return fire in this test
    config.wave.clearBonus = 0;
    config.wave.clearDelay = 5.0f;
    config.wave.formations.push_back(lineFormation(EnemyArchetype::Drone, 1, {-3.5f, 0.0f}));

    GameSession session;
    session.initialize(config, 1);
    session.clearEvents();

    Inputs fireP1{};
    fireP1[0].fire = true;

    bool sawHit = false;
    bool sawDestroyed = false;
    for (int frame = 0; frame < 120 && !sawDestroyed; ++frame) {
        session.update(kDt, fireP1);
        for (const GameEvent& event : session.events()) {
            if (event.type == GameEventType::EnemyHit && !sawHit) {
                sawHit = true;
                EXPECT_EQ(event.value, 10);
                EXPECT_EQ(event.playerIndex, 0);
                EXPECT_EQ(event.archetype, static_cast<int>(EnemyArchetype::Drone));
                EXPECT_EQ(session.enemiesRemaining(), 1u);
                for (const Enemy& enemy : session.enemies().enemies()) {
                    if (enemy.alive) {
                        EXPECT_EQ(enemy.health, 10);
                        EXPECT_GT(enemy.hitFlash, 0.0f);
                    }
                }
                EXPECT_EQ(session.player(0).damageDealt(), 10);
                EXPECT_EQ(session.score(), 0);
            }
            if (event.type == GameEventType::EnemyDestroyed) {
                sawDestroyed = true;
                EXPECT_EQ(event.value, 100);
                EXPECT_EQ(event.playerIndex, 0);
                EXPECT_EQ(event.archetype, static_cast<int>(EnemyArchetype::Drone));
            }
        }
        session.clearEvents();
    }
    ASSERT_TRUE(sawHit);
    ASSERT_TRUE(sawDestroyed);
    EXPECT_EQ(session.enemiesRemaining(), 0u);
    EXPECT_EQ(session.score(), 100);
    EXPECT_EQ(session.player(0).scoreContribution(), 100);
    EXPECT_EQ(session.player(0).damageDealt(), 20);
}

TEST(GameSession, EnemyShotHitsPlayerAndIsRetired) {
    GameplayConfig config = baseConfig();
    config.enemies.drone.speed = 0.0f;
    config.enemies.drone.fireInterval = 0.05f;
    config.enemies.drone.projectileSpeed = 8.0f;
    config.enemies.drone.projectileDamage = 12;
    config.wave.formations.push_back(lineFormation(EnemyArchetype::Drone, 1, {-3.5f, 0.0f}));

    GameSession session;
    session.initialize(config, 1);
    session.clearEvents();
    Inputs idle{};

    bool hit = false;
    for (int frame = 0; frame < 120 && !hit; ++frame) {
        session.update(kDt, idle);
        const GameEvent* event = findEvent(session, GameEventType::PlayerHit);
        if (event != nullptr) {
            hit = true;
            EXPECT_EQ(event->playerIndex, 0);
            EXPECT_EQ(event->value, 12);
        } else {
            session.clearEvents();
        }
    }
    ASSERT_TRUE(hit);
    EXPECT_EQ(session.player(0).shield(), 38);
    EXPECT_EQ(session.player(0).health(), 100);
    EXPECT_EQ(session.player(0).damageTaken(), 12);
    // The shot that hit was consumed; no live shot overlaps the ship anymore.
    const glm::vec2 shipPosition = session.player(0).position();
    for (const EnemyShot& shot : session.enemyShots().shots()) {
        if (!shot.alive) {
            continue;
        }
        const float reach = shot.radius + config.tuning.playerRadius;
        const glm::vec2 delta = shipPosition - shot.position;
        EXPECT_GT(glm::dot(delta, delta), reach * reach);
    }
}

TEST(GameSession, InvulnerablePlayerIgnoresShotsAndBodyCollisions) {
    GameplayConfig config = baseConfig();
    config.rules.initialInvulnerability = 30.0f;
    config.enemies.drone.speed = 0.0f;
    config.enemies.drone.fireInterval = 0.05f;
    config.enemies.drone.projectileSpeed = 8.0f;
    // Spawn the drone right on top of the player's spawn point.
    config.wave.formations.push_back(lineFormation(EnemyArchetype::Drone, 1, {-3.5f, -6.0f}));

    GameSession session;
    session.initialize(config, 1);
    session.clearEvents();
    Inputs idle{};
    step(session, idle, 30);

    EXPECT_EQ(session.player(0).shield(), 50);
    EXPECT_EQ(session.player(0).health(), 100);
    EXPECT_EQ(session.player(0).damageTaken(), 0);
    EXPECT_EQ(session.enemiesRemaining(), 1u);  // body contact did not consume the drone
    EXPECT_FALSE(hasEvent(session, GameEventType::PlayerHit));
    EXPECT_FALSE(hasEvent(session, GameEventType::EnemyDestroyed));
}

TEST(GameSession, EnemyBodyCollisionDamagesPlayerAndDestroysEnemyWithoutScore) {
    GameplayConfig config = baseConfig();
    config.tuning.enemyCollisionDamage = 30;
    config.enemies.drone.speed = 0.0f;
    config.enemies.drone.fireInterval = 100.0f;
    config.wave.clearBonus = 0;
    config.wave.clearDelay = 5.0f;
    config.wave.formations.push_back(lineFormation(EnemyArchetype::Drone, 1, {-3.5f, -6.0f}));

    GameSession session;
    session.initialize(config, 1);
    session.clearEvents();
    Inputs idle{};
    step(session, idle, 1);

    EXPECT_EQ(session.enemiesRemaining(), 0u);
    EXPECT_EQ(session.player(0).shield(), 20);
    EXPECT_EQ(session.player(0).health(), 100);
    EXPECT_EQ(session.score(), 0);
    const GameEvent* destroyed = findEvent(session, GameEventType::EnemyDestroyed);
    ASSERT_NE(destroyed, nullptr);
    EXPECT_EQ(destroyed->value, 0);
    const GameEvent* hit = findEvent(session, GameEventType::PlayerHit);
    ASSERT_NE(hit, nullptr);
    EXPECT_EQ(hit->value, 30);
}

// --- Wave lifecycle ----------------------------------------------------------

TEST(GameSession, WaveCompletesAwardsBonusAndStartsNextWaveWithScaledHealth) {
    GameplayConfig config = baseConfig();
    config.weapons.forType(WeaponType::PulseRepeater).fireInterval = 0.05f;
    config.enemies.drone.speed = 0.0f;
    config.enemies.drone.health = 10;
    config.enemies.drone.score = 100;
    config.enemies.drone.fireInterval = 100.0f;
    config.wave.clearDelay = 0.5f;
    config.wave.clearBonus = 250;
    config.wave.healthScalePerWave = 0.5f;
    config.wave.formations.push_back(
        lineFormation(EnemyArchetype::Drone, 2, {-3.5f, 0.0f}, 0.8f));

    GameSession session;
    session.initialize(config, 1);
    session.clearEvents();

    Inputs fireP1{};
    fireP1[0].fire = true;

    bool cleared = false;
    int completedBonus = -1;
    bool bonusWasUnattributed = false;
    for (int frame = 0; frame < 180 && !cleared; ++frame) {
        session.update(kDt, fireP1);
        for (const GameEvent& event : session.events()) {
            if (event.type == GameEventType::WaveCompleted) {
                cleared = true;
                completedBonus = event.value;
                bonusWasUnattributed = event.playerIndex == -1;
            }
        }
        if (!cleared) {
            session.clearEvents();
        }
    }
    ASSERT_TRUE(cleared);
    EXPECT_EQ(completedBonus, 250);
    EXPECT_TRUE(bonusWasUnattributed);
    EXPECT_EQ(session.wave(), 1);
    EXPECT_EQ(session.waveState(), WaveState::Intermission);
    EXPECT_EQ(session.enemiesRemaining(), 0u);
    EXPECT_EQ(session.enemyShots().activeCount(), 0u);
    EXPECT_EQ(session.score(), 450);  // 2 kills * 100 + 250 clear bonus
    EXPECT_EQ(session.player(0).scoreContribution(), 200);  // bonus is not attributed
    EXPECT_NEAR(session.intermissionRemaining(), 0.5f, 0.05f);
    session.clearEvents();

    // Stop firing and wait out the intermission.
    Inputs idle{};
    bool startedWaveTwo = false;
    for (int frame = 0; frame < 60 && !startedWaveTwo; ++frame) {
        session.update(kDt, idle);
        if (hasEvent(session, GameEventType::WaveStarted)) {
            const GameEvent* started = findEvent(session, GameEventType::WaveStarted);
            EXPECT_EQ(started->value, 2);
            startedWaveTwo = true;
        }
        session.clearEvents();
    }
    ASSERT_TRUE(startedWaveTwo);
    EXPECT_EQ(session.wave(), 2);

    // Next wave's formation spawns with scaled health: 10 * (1 + 0.5 * 1) = 15.
    step(session, idle, 2);
    ASSERT_EQ(session.enemiesRemaining(), 2u);
    for (const Enemy& enemy : session.enemies().enemies()) {
        if (!enemy.alive) {
            continue;
        }
        EXPECT_EQ(enemy.maxHealth, 15);
        EXPECT_EQ(enemy.health, 15);
    }
}

TEST(GameSession, SinglePlayerCompletesWaveWithoutCoopPartner) {
    GameplayConfig config = baseConfig();
    config.tuning.baseFireInterval = 0.05f;
    config.enemies.drone.speed = 0.0f;
    config.enemies.drone.health = 10;
    config.enemies.drone.score = 50;
    config.enemies.drone.fireInterval = 100.0f;
    config.wave.clearDelay = 0.25f;
    config.wave.clearBonus = 100;
    config.wave.formations.push_back(lineFormation(EnemyArchetype::Drone, 1, {-3.5f, 0.0f}));

    GameSession session;
    session.initialize(config, 1);
    ASSERT_EQ(session.playerCount(), 1);
    EXPECT_EQ(session.player(1).state(), PlayerLifeState::Defeated);
    session.clearEvents();

    Inputs inputs{};
    inputs[0].fire = true;
    inputs[1].fire = true;  // inactive slot must be ignored entirely
    inputs[1].move = {1.0f, 0.0f};

    bool cleared = false;
    for (int frame = 0; frame < 180 && !cleared; ++frame) {
        session.update(kDt, inputs);
        cleared = hasEvent(session, GameEventType::WaveCompleted);
        if (!cleared) {
            session.clearEvents();
        }
    }
    ASSERT_TRUE(cleared);
    EXPECT_EQ(session.score(), 150);  // 50 kill + 100 bonus
    EXPECT_EQ(session.player(0).scoreContribution(), 50);
    EXPECT_EQ(session.player(0).shotsFired() > 0, true);
    EXPECT_EQ(session.player(1).shotsFired(), 0);
    EXPECT_EQ(session.lives(), 3);
    EXPECT_FALSE(session.isGameOver());

    Inputs idle{};
    step(session, idle, 20);  // > 0.25 s intermission
    EXPECT_EQ(session.wave(), 2);
}

TEST(GameSession, TwoPlayerCoopTracksContributionsIndependently) {
    GameplayConfig config = baseConfig();
    config.tuning.baseFireInterval = 0.05f;
    config.enemies.drone.speed = 0.0f;
    config.enemies.drone.health = 10;
    config.enemies.drone.score = 100;
    config.enemies.drone.fireInterval = 100.0f;
    config.wave.clearDelay = 2.0f;
    config.wave.clearBonus = 250;
    // Spawn above player 2's default spawn (3.5, -6).
    config.wave.formations.push_back(lineFormation(EnemyArchetype::Drone, 1, {3.5f, 0.0f}));

    GameSession session;
    session.initialize(config, 2);
    session.clearEvents();

    Inputs inputs{};
    inputs[1].fire = true;  // only player 2 shoots

    bool cleared = false;
    for (int frame = 0; frame < 180 && !cleared; ++frame) {
        session.update(kDt, inputs);
        cleared = hasEvent(session, GameEventType::WaveCompleted);
        if (!cleared) {
            session.clearEvents();
        }
    }
    ASSERT_TRUE(cleared);
    EXPECT_EQ(session.score(), 350);  // 100 kill + 250 shared bonus
    EXPECT_EQ(session.player(1).scoreContribution(), 100);
    EXPECT_EQ(session.player(0).scoreContribution(), 0);
    EXPECT_EQ(session.player(0).shotsFired(), 0);
    EXPECT_GT(session.player(1).shotsFired(), 0);
    EXPECT_EQ(session.lives(), 3);

    // Shared lives: destroying P2 consumes one shared life and P1 keeps playing.
    session.damagePlayer(1, 1000);
    EXPECT_EQ(session.lives(), 2);
    EXPECT_EQ(session.player(1).state(), PlayerLifeState::Respawning);
    EXPECT_EQ(session.player(0).state(), PlayerLifeState::Active);
    EXPECT_FALSE(session.isGameOver());
}

TEST(GameSession, EnemiesLeavingTheBottomDespawnWithoutScore) {
    GameplayConfig config = baseConfig();
    config.enemies.drone.speed = 20.0f;
    config.enemies.drone.fireInterval = 100.0f;
    config.wave.clearBonus = 0;
    config.wave.clearDelay = 1.0f;
    config.wave.formations.push_back(lineFormation(EnemyArchetype::Drone, 1, {0.0f, 8.0f}));

    GameSession session;
    session.initialize(config, 1);
    session.clearEvents();
    Inputs idle{};

    bool gone = false;
    for (int frame = 0; frame < 120 && !gone; ++frame) {
        session.update(kDt, idle);
        gone = session.enemiesRemaining() == 0u;
        if (!gone) {
            session.clearEvents();
        }
    }
    ASSERT_TRUE(gone);
    EXPECT_EQ(session.score(), 0);
    EXPECT_FALSE(hasEvent(session, GameEventType::EnemyDestroyed));
    EXPECT_EQ(session.waveState(), WaveState::Intermission);
}

TEST(GameSession, GameOverFreezesWaveSimulationAndEmitsEvents) {
    GameplayConfig config = baseConfig();
    config.rules.sharedLives = 1;
    config.enemies.drone.speed = 1.0f;
    config.enemies.drone.fireInterval = 100.0f;
    config.wave.formations.push_back(lineFormation(EnemyArchetype::Drone, 1, {0.0f, 4.0f}));

    GameSession session;
    session.initialize(config, 1);
    session.clearEvents();
    Inputs idle{};
    step(session, idle, 5);
    ASSERT_EQ(session.enemiesRemaining(), 1u);

    session.damagePlayer(0, 1000);
    EXPECT_TRUE(session.isGameOver());
    EXPECT_EQ(session.player(0).state(), PlayerLifeState::Defeated);
    EXPECT_TRUE(hasEvent(session, GameEventType::PlayerHit));
    EXPECT_TRUE(hasEvent(session, GameEventType::PlayerDestroyed));
    EXPECT_TRUE(hasEvent(session, GameEventType::GameOver));

    glm::vec2 enemyPosition{0.0f, 0.0f};
    for (const Enemy& enemy : session.enemies().enemies()) {
        if (enemy.alive) {
            enemyPosition = enemy.position;
        }
    }
    const std::uint32_t ticks = session.tickCount();
    const std::size_t eventCount = session.events().size();
    step(session, idle, 20);
    EXPECT_EQ(session.tickCount(), ticks);
    EXPECT_EQ(session.events().size(), eventCount);
    for (const Enemy& enemy : session.enemies().enemies()) {
        if (enemy.alive) {
            EXPECT_FLOAT_EQ(enemy.position.x, enemyPosition.x);
            EXPECT_FLOAT_EQ(enemy.position.y, enemyPosition.y);
        }
    }
}

// --- Pool primitives ---------------------------------------------------------

TEST(EnemyPool, RespectsCapacityAndReusesRetiredSlots) {
    EnemyPool pool;
    pool.initialize(2);
    Enemy prototype;
    prototype.alive = true;
    prototype.scoreValue = 42;
    EXPECT_EQ(pool.spawn(prototype), 0);
    EXPECT_EQ(pool.spawn(prototype), 1);
    EXPECT_EQ(pool.spawn(prototype), -1);
    EXPECT_EQ(pool.activeCount(), 2u);
    EXPECT_TRUE(pool.retire(0));
    EXPECT_FALSE(pool.retire(0));
    EXPECT_EQ(pool.activeCount(), 1u);
    EXPECT_EQ(pool.spawn(prototype), 0);
    EXPECT_EQ(pool.activeCount(), 2u);
    pool.clear();
    EXPECT_EQ(pool.activeCount(), 0u);

    EnemyShotPool shots;
    shots.initialize(2);
    EnemyShot shot;
    shot.lifetime = 0.1f;
    shot.velocity = {0.0f, -10.0f};
    EXPECT_TRUE(shots.spawn(shot));
    EXPECT_TRUE(shots.spawn(shot));
    EXPECT_FALSE(shots.spawn(shot));
    shots.update(0.05f, {16.0f, 9.0f});
    EXPECT_EQ(shots.activeCount(), 2u);
    shots.update(0.2f, {16.0f, 9.0f});
    EXPECT_EQ(shots.activeCount(), 0u);
}
