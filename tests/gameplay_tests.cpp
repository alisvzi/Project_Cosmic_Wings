#include <gtest/gtest.h>

#include "gameplay/GameSession.h"
#include "gameplay/GameplayConfig.h"
#include "gameplay/Player.h"
#include "gameplay/ProjectilePool.h"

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

/// Config with all invulnerability windows disabled so damage tests are exact.
GameplayConfig combatConfig() {
    GameplayConfig config = GameplayConfig::defaults();
    config.rules.initialInvulnerability = 0.0f;
    config.rules.respawnInvulnerability = 0.0f;
    config.rules.respawnDelay = 0.5f;
    return config;
}

}  // namespace

TEST(GameplayConfig, DefaultsMatchDocumentedCoopRules) {
    const GameplayConfig config = GameplayConfig::defaults();
    EXPECT_EQ(config.rules.sharedLives, 3);
    EXPECT_FLOAT_EQ(config.rules.respawnDelay, 2.0f);
    EXPECT_FLOAT_EQ(config.rules.respawnInvulnerability, 1.5f);
    EXPECT_TRUE(config.rules.trackContributions);
    EXPECT_FLOAT_EQ(config.tuning.playfieldHalfExtents.x, 16.0f);
    EXPECT_FLOAT_EQ(config.tuning.playfieldHalfExtents.y, 9.0f);
}

TEST(GameplayConfig, LoadsJsonOverridesAndRejectsBadData) {
    const std::string json = R"({
      "tuning": {"playerSpeed": 14.0, "baseFireInterval": 0.1, "playerMaxHealth": 80},
      "rules": {"sharedLives": 5, "respawnDelay": 1.0, "trackContributions": false}
    })";
    GameplayConfig config;
    std::string error;
    ASSERT_TRUE(GameplayConfig::loadFromJson(json, &config, &error)) << error;
    EXPECT_FLOAT_EQ(config.tuning.playerSpeed, 14.0f);
    EXPECT_FLOAT_EQ(config.tuning.baseFireInterval, 0.1f);
    EXPECT_EQ(config.tuning.playerMaxHealth, 80);
    EXPECT_EQ(config.rules.sharedLives, 5);
    EXPECT_FLOAT_EQ(config.rules.respawnDelay, 1.0f);
    EXPECT_FALSE(config.rules.trackContributions);
    // Untouched keys keep their defaults.
    EXPECT_FLOAT_EQ(config.tuning.baseProjectileDamage, 10.0f);

    EXPECT_FALSE(GameplayConfig::loadFromJson("{ not json", &config, &error));
    EXPECT_FALSE(error.empty());
    error.clear();
    EXPECT_FALSE(GameplayConfig::loadFromJson(R"({"tuning": {"playerSpeed": "fast"}})",
                                              &config, &error));
    EXPECT_FALSE(error.empty());
    error.clear();
    EXPECT_FALSE(GameplayConfig::loadFromJson(R"({"rules": {"sharedLives": 1.5}})", &config,
                                              &error));
    EXPECT_FALSE(error.empty());
}

TEST(GameSession, StartsTwoIndependentPlayersAtSpawnPoints) {
    GameSession session;
    session.initialize(GameplayConfig::defaults(), 2);
    ASSERT_EQ(session.playerCount(), 2);
    EXPECT_EQ(session.lives(), 3);
    EXPECT_EQ(session.score(), 0);
    EXPECT_FALSE(session.isGameOver());

    const Player& p1 = session.player(0);
    const Player& p2 = session.player(1);
    EXPECT_TRUE(p1.isAlive());
    EXPECT_TRUE(p2.isAlive());
    EXPECT_EQ(p1.index(), 0);
    EXPECT_EQ(p2.index(), 1);
    EXPECT_FLOAT_EQ(p1.position().x, -3.5f);
    EXPECT_FLOAT_EQ(p2.position().x, 3.5f);
    EXPECT_EQ(p1.health(), 100);
    EXPECT_EQ(p1.shield(), 50);
    EXPECT_EQ(p2.health(), 100);
    EXPECT_EQ(p2.shield(), 50);
}

TEST(GameSession, TwoPlayersMoveAndFireSimultaneously) {
    GameSession session;
    session.initialize(GameplayConfig::defaults(), 2);

    Inputs inputs{};
    inputs[0].move = {1.0f, 0.0f};   // P1 right
    inputs[0].fire = true;
    inputs[1].move = {-1.0f, 0.0f};  // P2 left
    inputs[1].fire = true;

    const float p1StartX = session.player(0).position().x;
    const float p2StartX = session.player(1).position().x;

    step(session, inputs, 1);

    // Both ships moved in opposite directions in the same tick.
    EXPECT_GT(session.player(0).position().x, p1StartX);
    EXPECT_LT(session.player(1).position().x, p2StartX);
    EXPECT_FLOAT_EQ(session.player(0).position().y, -6.0f);
    EXPECT_FLOAT_EQ(session.player(1).position().y, -6.0f);

    // Each player fired exactly one shot attributed to its own slot.
    EXPECT_EQ(session.player(0).shotsFired(), 1);
    EXPECT_EQ(session.player(1).shotsFired(), 1);
    EXPECT_EQ(session.projectiles().activeCount(), 2u);

    int owner0 = 0;
    int owner1 = 0;
    for (const Projectile& projectile : session.projectiles().projectiles()) {
        if (!projectile.alive) {
            continue;
        }
        if (projectile.owner == 0) ++owner0;
        if (projectile.owner == 1) ++owner1;
        EXPECT_GT(projectile.velocity.y, 0.0f);
        EXPECT_FLOAT_EQ(projectile.velocity.x, 0.0f);
    }
    EXPECT_EQ(owner0, 1);
    EXPECT_EQ(owner1, 1);

    // One player's input never moves the other ship.
    Inputs onlyP1{};
    onlyP1[0].move = {0.0f, 1.0f};
    const float p2BeforeX = session.player(1).position().x;
    const float p2BeforeY = session.player(1).position().y;
    step(session, onlyP1, 5);
    EXPECT_GT(session.player(0).position().y, -6.0f);
    EXPECT_FLOAT_EQ(session.player(1).position().x, p2BeforeX);
    EXPECT_FLOAT_EQ(session.player(1).position().y, p2BeforeY);
}

TEST(GameSession, MovementIsClampedToPlayfield) {
    GameSession session;
    session.initialize(GameplayConfig::defaults(), 2);

    Inputs inputs{};
    inputs[0].move = {1.0f, 1.0f};   // diagonal up-right
    inputs[1].move = {-1.0f, -1.0f}; // diagonal down-left
    step(session, inputs, 600);

    const GameplayTuning& tuning = session.config().tuning;
    const float limitX = tuning.playfieldHalfExtents.x - tuning.playfieldMargin;
    const float limitY = tuning.playfieldHalfExtents.y - tuning.playfieldMargin;

    EXPECT_NEAR(session.player(0).position().x, limitX, 1.0e-4f);
    EXPECT_NEAR(session.player(0).position().y, limitY, 1.0e-4f);
    EXPECT_NEAR(session.player(1).position().x, -limitX, 1.0e-4f);
    EXPECT_NEAR(session.player(1).position().y, -limitY, 1.0e-4f);
}

TEST(GameSession, FireRateIsLimitedByCooldown) {
    GameSession session;
    session.initialize(GameplayConfig::defaults(), 1);

    Inputs inputs{};
    inputs[0].fire = true;
    step(session, inputs, 60);  // one second at 60 Hz, fire interval 0.16 s

    // Fires on frames 0, 10, 20, 30, 40, 50 -> 6 shots. Earlier shots have
    // already left the playfield at 26 u/s, so only the latest ones remain.
    EXPECT_EQ(session.player(0).shotsFired(), 6);
    EXPECT_GT(session.projectiles().activeCount(), 0u);
    EXPECT_LE(session.projectiles().activeCount(), 6u);

    // Player 2 slot is inactive in single-player mode.
    EXPECT_EQ(session.player(1).state(), PlayerLifeState::Defeated);
}

TEST(GameSession, OverdriveSpecialBoostsFireRateAndDamage) {
    GameplayConfig config = GameplayConfig::defaults();
    config.rules.initialInvulnerability = 0.0f;
    GameSession session;
    session.initialize(config, 1);

    Inputs inputs{};
    inputs[0].special = true;
    inputs[0].specialPressed = true;
    step(session, inputs, 1);

    Player& p1 = session.player(0);
    EXPECT_TRUE(p1.isOverdriveActive());
    EXPECT_FLOAT_EQ(p1.special().cooldown, config.tuning.specialCooldown);
    EXPECT_FLOAT_EQ(p1.effectiveFireInterval(),
                    config.tuning.baseFireInterval / config.tuning.overdriveFireRateMultiplier);
    EXPECT_FLOAT_EQ(p1.currentDamage(),
                    config.tuning.baseProjectileDamage *
                        config.tuning.overdriveDamageMultiplier);

    // Cannot stack the ability while it is active.
    inputs[0].specialPressed = true;
    step(session, inputs, 1);
    EXPECT_TRUE(p1.isOverdriveActive());

    // A shot fired during overdrive carries the boosted damage.
    inputs[0].special = false;
    inputs[0].specialPressed = false;
    inputs[0].fire = true;
    step(session, inputs, 1);
    bool foundBoostedShot = false;
    for (const Projectile& projectile : session.projectiles().projectiles()) {
        if (projectile.alive && projectile.owner == 0 &&
            projectile.damage ==
                static_cast<int>(std::lround(config.tuning.baseProjectileDamage *
                                             config.tuning.overdriveDamageMultiplier))) {
            foundBoostedShot = true;
        }
    }
    EXPECT_TRUE(foundBoostedShot);

    // After the active window the ship returns to normal damage.
    inputs[0].fire = false;
    step(session, inputs, 200);  // > 3.0 s
    EXPECT_FALSE(p1.isOverdriveActive());
    EXPECT_FLOAT_EQ(p1.currentDamage(), config.tuning.baseProjectileDamage);
    EXPECT_FALSE(p1.canActivateSpecial());  // still cooling down

    // After the full cooldown the ability is ready again.
    step(session, inputs, 300);  // > 8.0 s total
    EXPECT_TRUE(p1.canActivateSpecial());
    EXPECT_TRUE(p1.tryActivateSpecial());
}

TEST(GameSession, DamageAppliesToShieldThenHealthAndRespectsInvulnerability) {
    GameplayConfig config = combatConfig();
    GameSession session;
    session.initialize(config, 1);
    Player& p1 = session.player(0);

    // 30 damage: shield 50 -> 20, health untouched.
    session.damagePlayer(0, 30);
    EXPECT_EQ(p1.shield(), 20);
    EXPECT_EQ(p1.health(), 100);
    EXPECT_EQ(p1.damageTaken(), 30);

    // 30 damage: shield absorbs 20, 10 spills into health.
    session.damagePlayer(0, 30);
    EXPECT_EQ(p1.shield(), 0);
    EXPECT_EQ(p1.health(), 90);

    // A non-lethal hit while invulnerable is ignored completely.
    config.rules.initialInvulnerability = 1.0f;
    GameSession protectedSession;
    protectedSession.initialize(config, 1);
    protectedSession.damagePlayer(0, 40);
    EXPECT_EQ(protectedSession.player(0).shield(), 50);
    EXPECT_EQ(protectedSession.player(0).health(), 100);
    Inputs idle{};
    step(protectedSession, idle, 61);  // > 1.0 s
    EXPECT_FALSE(protectedSession.player(0).isInvulnerable());
    protectedSession.damagePlayer(0, 40);
    EXPECT_EQ(protectedSession.player(0).shield(), 10);
}

TEST(GameSession, DestroyedShipUsesSharedLifeAndRespawns) {
    GameplayConfig config = combatConfig();
    config.rules.respawnDelay = 0.5f;
    config.rules.respawnInvulnerability = 0.25f;
    GameSession session;
    session.initialize(config, 2);
    Inputs idle{};

    EXPECT_EQ(session.lives(), 3);

    // P2 moves away from its spawn so we can verify the respawn position.
    Inputs moveP2{};
    moveP2[1].move = {1.0f, 0.0f};
    step(session, moveP2, 20);
    ASSERT_GT(session.player(1).position().x, config.tuning.spawnP2.x + 0.5f);

    // Lethal hit on P2: one shared life consumed, ship waits to respawn.
    session.damagePlayer(1, 1000);
    EXPECT_EQ(session.lives(), 2);
    EXPECT_EQ(session.player(1).state(), PlayerLifeState::Respawning);
    EXPECT_FALSE(session.player(1).isAlive());
    EXPECT_TRUE(session.player(0).isAlive());  // P1 unaffected
    EXPECT_FALSE(session.isGameOver());

    // Respawning ship ignores input and cannot fire.
    Inputs p2Fires{};
    p2Fires[1].fire = true;
    p2Fires[1].move = {0.0f, 1.0f};
    step(session, p2Fires, 10);
    EXPECT_EQ(session.player(1).state(), PlayerLifeState::Respawning);
    EXPECT_EQ(session.player(1).shotsFired(), 0);

    // After the respawn delay the ship returns at its spawn point with full
    // health/shield and temporary invulnerability.
    step(session, idle, 25);  // total 35 frames > 0.5 s
    EXPECT_EQ(session.player(1).state(), PlayerLifeState::Active);
    EXPECT_FLOAT_EQ(session.player(1).position().x, config.tuning.spawnP2.x);
    EXPECT_FLOAT_EQ(session.player(1).position().y, config.tuning.spawnP2.y);
    EXPECT_EQ(session.player(1).health(), config.tuning.playerMaxHealth);
    EXPECT_EQ(session.player(1).shield(), config.tuning.playerMaxShield);
    EXPECT_TRUE(session.player(1).isInvulnerable());

    // Respawn protection blocks damage, then expires.
    session.damagePlayer(1, 500);
    EXPECT_EQ(session.player(1).state(), PlayerLifeState::Active);
    EXPECT_EQ(session.player(1).health(), config.tuning.playerMaxHealth);
    step(session, idle, 20);
    EXPECT_FALSE(session.player(1).isInvulnerable());
}

TEST(GameSession, SharedLivesRunOutThenGameOverWhenAllShipsDefeated) {
    GameplayConfig config = combatConfig();
    config.rules.sharedLives = 2;
    config.rules.respawnDelay = 0.25f;
    GameSession session;
    session.initialize(config, 2);
    Inputs idle{};

    // First death: lives 2 -> 1, P1 respawns.
    session.damagePlayer(0, 1000);
    EXPECT_EQ(session.lives(), 1);
    EXPECT_EQ(session.player(0).state(), PlayerLifeState::Respawning);
    step(session, idle, 20);
    EXPECT_EQ(session.player(0).state(), PlayerLifeState::Active);

    // Second death: lives 1 -> 0, no respawn left -> P1 is out, P2 still plays.
    session.damagePlayer(0, 1000);
    EXPECT_EQ(session.lives(), 0);
    EXPECT_EQ(session.player(0).state(), PlayerLifeState::Defeated);
    EXPECT_EQ(session.player(1).state(), PlayerLifeState::Active);
    EXPECT_FALSE(session.isGameOver());

    // P1's slot stays dead even if its input is active.
    Inputs p1Fires{};
    p1Fires[0].fire = true;
    step(session, p1Fires, 30);
    EXPECT_EQ(session.player(0).state(), PlayerLifeState::Defeated);
    EXPECT_EQ(session.player(0).shotsFired(), 0);

    // P2's destruction ends the session.
    session.damagePlayer(1, 1000);
    EXPECT_EQ(session.player(1).state(), PlayerLifeState::Defeated);
    EXPECT_TRUE(session.isGameOver());
    EXPECT_EQ(session.state(), SessionState::GameOver);

    // Game over freezes the simulation.
    const std::uint32_t ticks = session.tickCount();
    Inputs stillFiring{};
    stillFiring[1].fire = true;
    step(session, stillFiring, 10);
    EXPECT_EQ(session.tickCount(), ticks);
    EXPECT_EQ(session.player(1).shotsFired(), 0);
}

TEST(GameSession, SinglePlayerDestroyedWithNoLivesEndsSession) {
    GameplayConfig config = combatConfig();
    config.rules.sharedLives = 1;
    GameSession session;
    session.initialize(config, 1);

    session.damagePlayer(0, 1000);
    EXPECT_EQ(session.lives(), 0);
    EXPECT_EQ(session.player(0).state(), PlayerLifeState::Defeated);
    EXPECT_TRUE(session.isGameOver());
}

TEST(GameSession, ProjectilesExpireOrLeaveThePlayfield) {
    GameplayConfig config = GameplayConfig::defaults();
    WeaponDef& starter = config.weapons.forType(WeaponType::PulseRepeater);
    starter.projectileLifetime = 0.2f;
    starter.fireInterval = 0.05f;
    GameSession session;
    session.initialize(config, 1);

    Inputs inputs{};
    inputs[0].fire = true;
    step(session, inputs, 1);
    ASSERT_EQ(session.projectiles().activeCount(), 1u);
    EXPECT_GT(session.projectiles().projectiles()[0].position.y,
              session.player(0).position().y);

    // Stop firing; every projectile expires after its lifetime.
    inputs[0].fire = false;
    step(session, inputs, 30);
    EXPECT_EQ(session.projectiles().activeCount(), 0u);

    // Pool capacity is respected.
    ProjectilePool pool;
    pool.initialize(2);
    Projectile prototype;
    prototype.lifetime = 10.0f;
    EXPECT_TRUE(pool.spawn(prototype));
    EXPECT_TRUE(pool.spawn(prototype));
    EXPECT_FALSE(pool.spawn(prototype));
    EXPECT_EQ(pool.activeCount(), 2u);
    pool.update(0.5f, {16.0f, 9.0f});
    EXPECT_EQ(pool.activeCount(), 2u);
    EXPECT_TRUE(pool.retire(0));
    EXPECT_EQ(pool.activeCount(), 1u);
    EXPECT_TRUE(pool.spawn(prototype));
    EXPECT_EQ(pool.activeCount(), 2u);
}

TEST(GameSession, SharedScoreAndPerPlayerContribution) {
    GameplayConfig config = GameplayConfig::defaults();
    GameSession session;
    session.initialize(config, 2);

    session.awardScore(100, 0);
    session.awardScore(50, 1);
    EXPECT_EQ(session.score(), 150);
    EXPECT_EQ(session.player(0).scoreContribution(), 100);
    EXPECT_EQ(session.player(1).scoreContribution(), 50);

    // Negative points are ignored.
    session.awardScore(-20, 0);
    EXPECT_EQ(session.score(), 150);

    // With contribution tracking disabled only the shared score changes.
    config.rules.trackContributions = false;
    GameSession untracked;
    untracked.initialize(config, 2);
    untracked.awardScore(75, 0);
    EXPECT_EQ(untracked.score(), 75);
    EXPECT_EQ(untracked.player(0).scoreContribution(), 0);
}

TEST(GameSession, ResetRestoresFullSession) {
    GameplayConfig config = combatConfig();
    GameSession session;
    session.initialize(config, 2);

    session.awardScore(200, 0);
    session.damagePlayer(0, 1000);
    step(session, Inputs{}, 5);
    EXPECT_EQ(session.lives(), 2);

    session.reset();
    EXPECT_EQ(session.lives(), 3);
    EXPECT_EQ(session.score(), 0);
    EXPECT_EQ(session.projectiles().activeCount(), 0u);
    EXPECT_EQ(session.state(), SessionState::Playing);
    EXPECT_EQ(session.tickCount(), 0u);
    for (int index = 0; index < 2; ++index) {
        const Player& ship = session.player(index);
        EXPECT_TRUE(ship.isAlive());
        EXPECT_EQ(ship.health(), config.tuning.playerMaxHealth);
        EXPECT_EQ(ship.shield(), config.tuning.playerMaxShield);
        EXPECT_EQ(ship.shotsFired(), 0);
        EXPECT_EQ(ship.scoreContribution(), 0);
        EXPECT_FLOAT_EQ(ship.position().x, session.spawnFor(index).x);
    }
}

TEST(Player, DamageIsIgnoredWhileDefeated) {
    GameplayConfig config = combatConfig();
    Player player;
    player.reset(0, config, {0.0f, 0.0f}, 0.0f);
    EXPECT_TRUE(player.takeDamage(1000));
    player.markDefeated();
    EXPECT_FALSE(player.takeDamage(10));
    EXPECT_EQ(player.state(), PlayerLifeState::Defeated);
    EXPECT_EQ(player.health(), 0);
    EXPECT_FALSE(player.canFire());
    EXPECT_FALSE(player.tryActivateSpecial());
}
