#include <gtest/gtest.h>

#include "gameplay/Enemy.h"
#include "gameplay/GameSession.h"
#include "gameplay/GameplayConfig.h"
#include "gameplay/Sentinel.h"
#include "gameplay/Weapon.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace cw::gameplay;
using cw::input::PlayerInput;

namespace {

constexpr float kDt = 1.0f / 60.0f;
using Inputs = std::array<PlayerInput, GameSession::kMaxPlayers>;

std::filesystem::path findRepoPath(const std::filesystem::path& relative) {
    for (const char* prefix : {"", "../", "../../"}) {
        const std::filesystem::path candidate = std::filesystem::path(prefix) / relative;
        std::error_code error;
        if (std::filesystem::exists(candidate, error)) {
            return candidate;
        }
    }
    return {};
}

void step(GameSession& session, int frames, Inputs inputs = {}) {
    for (int i = 0; i < frames; ++i) {
        session.update(kDt, inputs);
    }
}

/// Chapter 4 (wave 40) by default: one stationary Sentinel, no courier, no
/// formations, no drops and a long intermission so the wave stays in place.
GameplayConfig sentinelConfig(int wave = 40, int players = 1) {
    (void)wave;
    (void)players;
    GameplayConfig config = GameplayConfig::defaults();
    config.rules.initialInvulnerability = 0.0f;
    config.rules.respawnInvulnerability = 0.0f;
    config.wave.clearDelay = 100.0f;
    config.wave.clearBonus = 0;
    config.wave.formations.clear();
    config.pickups.dropChance = 0.0f;
    config.pickups.charityBatch = 0;
    config.hazards.enabled = false;
    config.courier.enabled = false;
    config.supplyRun.enabled = false;
    config.featuresSentinel = true;
    config.sentinel.definitionEnabled = true;
    return config;
}

GameSession makeSession(const GameplayConfig& config, int wave, int players = 1) {
    GameSession session;
    session.initialize(config, players, wave);
    return session;
}

int sentinelCount(const GameSession& session) {
    int count = 0;
    for (const Enemy& enemy : session.enemies().enemies()) {
        if (enemy.alive && enemy.archetype == EnemyArchetype::Sentinel) {
            ++count;
        }
    }
    return count;
}

Enemy* firstSentinel(GameSession& session, int occurrence = 0) {
    int seen = 0;
    for (Enemy& enemy : session.enemies().enemies()) {
        if (!enemy.alive || enemy.archetype != EnemyArchetype::Sentinel) {
            continue;
        }
        if (seen == occurrence) {
            return &enemy;
        }
        ++seen;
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

const GameEvent* findEvent(const GameSession& session, GameEventType type) {
    for (const GameEvent& event : session.events()) {
        if (event.type == type) {
            return &event;
        }
    }
    return nullptr;
}

Projectile makeShot(glm::vec2 position, int damage, ShotVisual visual = ShotVisual::Bolt) {
    Projectile shot;
    shot.position = position;
    shot.velocity = {0.0f, 0.0f};
    shot.radius = 0.30f;
    shot.lifetime = 2.4f;
    shot.damage = damage;
    shot.owner = 0;
    shot.pierce = 1;
    shot.visual = static_cast<int>(visual);
    return shot;
}

void harden(Enemy* enemy) {
    ASSERT_NE(enemy, nullptr);
    enemy->health = 100000;
    enemy->maxHealth = 100000;
}

/// Spawns one projectile `distance` away at `angleDeg` around the Sentinel and
/// applies it with one simulation tick. Returns the EnemyHit value (effective
/// damage) or -1 when no hit event was emitted.
int hitSentinel(GameSession& session, Enemy& enemy, int damage, float angleDeg,
                ShotVisual visual, float distance = 0.5f) {
    const float radians = glm::radians(angleDeg);
    const glm::vec2 origin = enemy.position +
                             glm::vec2{std::cos(radians), std::sin(radians)} * distance;
    Projectile shot = makeShot(origin, damage, visual);
    session.projectiles().spawn(shot);
    const std::size_t before = session.events().size();
    step(session, 1);
    for (std::size_t i = before; i < session.events().size(); ++i) {
        const GameEvent& event = session.events()[i];
        if (event.type == GameEventType::EnemyHit &&
            event.archetype == static_cast<int>(EnemyArchetype::Sentinel)) {
            return event.value;
        }
    }
    return -1;
}

void stepUntilCharging(GameSession& session, int maxFrames = 1200) {
    for (int frame = 0; frame < maxFrames; ++frame) {
        step(session, 1);
        if (findEvent(session, GameEventType::SentinelBurstCharging) != nullptr) {
            return;
        }
    }
}

}  // namespace

TEST(SentinelStats, ChapterTableMatchesDesign) {
    EXPECT_FLOAT_EQ(sentinelChapterHealthMultiplier(4), 1.35f);
    EXPECT_FLOAT_EQ(sentinelChapterHealthMultiplier(6), 1.59f);
    EXPECT_FLOAT_EQ(sentinelChapterHealthMultiplier(7), 1.73f);
    EXPECT_FLOAT_EQ(sentinelChapterHealthMultiplier(8), 1.88f);
    EXPECT_FLOAT_EQ(sentinelChapterHealthMultiplier(9), 2.04f);
    EXPECT_FLOAT_EQ(sentinelChapterHealthMultiplier(10), 2.22f);
    EXPECT_FLOAT_EQ(sentinelChapterHealthMultiplier(5), 1.0f);
    EXPECT_EQ(sentinelChapterLimit(1), 0);
    EXPECT_EQ(sentinelChapterLimit(4), 1);
    EXPECT_EQ(sentinelChapterLimit(5), 0);
    EXPECT_EQ(sentinelChapterLimit(7), 2);
    EXPECT_EQ(sentinelChapterLimit(10), 3);
    EXPECT_STREQ(sentinelStateName(SentinelState::Venting), "venting");
}

TEST(SentinelConfig, ShippedJsonMatchesBuiltInDefaults) {
    GameplayConfig config;
    std::string error;
    ASSERT_TRUE(GameplayConfig::loadFromFile(findRepoPath("assets/data/gameplay.json"), &config,
                                             &error))
        << error;
    EXPECT_TRUE(config.featuresSentinel);
    EXPECT_TRUE(config.sentinel.active());
    EXPECT_EQ(config.sentinel.baseHp, 125);
    EXPECT_EQ(config.sentinel.baseScore, 450);
    EXPECT_FLOAT_EQ(config.sentinel.armor.arcDegrees, 110.0f);
    EXPECT_FLOAT_EQ(config.sentinel.armor.protectedDamageMultiplier, 0.30f);
    EXPECT_FLOAT_EQ(config.sentinel.armor.prismDamageMultiplier, 0.70f);
    EXPECT_FLOAT_EQ(config.sentinel.armor.mortarSplashMultiplier, 0.80f);
    EXPECT_FLOAT_EQ(config.sentinel.armor.arcChainMultiplier, 0.85f);
    EXPECT_FLOAT_EQ(config.sentinel.burst.telegraphDuration, 0.55f);
    EXPECT_EQ(config.sentinel.burst.shotCount, 3);
    EXPECT_TRUE(config.sentinel.chapterAllowed(4));
    EXPECT_FALSE(config.sentinel.chapterAllowed(5));
    EXPECT_EQ(config.enemies.sentinel.health, 125);
}

TEST(SentinelConfig, RejectsMalformedJsonAndNormalisesValidInput) {
    GameplayConfig config;
    std::string error;
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"features":{"sentinel":"yes"},"sentinel":{"enabled":true}})", &config, &error));
    EXPECT_FALSE(error.empty());
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"sentinel":{"armor":{"arcDegrees":999}}})", &config, &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"sentinel":{"burst":{"shotCount":-3}}})", &config, &error));
    ASSERT_TRUE(GameplayConfig::loadFromJson(
        R"({"features":{"sentinel":true},"sentinel":{"enabled":true,
            "excludedChapters":[5,2],"armor":{"rotationSpeed":-5,"ventDuration":0.0},
            "burst":{"telegraphDuration":0.01,"shotCount":20}}})",
        &config, &error))
        << error;
    EXPECT_TRUE(config.sentinel.active());
    EXPECT_FALSE(config.sentinel.chapterAllowed(5));
    EXPECT_FALSE(config.sentinel.chapterAllowed(2));
    EXPECT_FLOAT_EQ(config.sentinel.armor.arcDegrees, 110.0f);
    EXPECT_GE(config.sentinel.armor.ventDuration, 0.1f);
    EXPECT_GE(config.sentinel.burst.telegraphDuration, 0.05f);
    EXPECT_LE(config.sentinel.burst.shotCount, 8);
}

TEST(SentinelDeployment, FirstEligibleChapterIsVelithCrown) {
    GameSession early = makeSession(sentinelConfig(), 30);
    EXPECT_EQ(sentinelCount(early), 0);
    GameSession first;
    first.initialize(sentinelConfig(), 1, 40);
    EXPECT_EQ(sentinelCount(first), 1);
}

TEST(SentinelDeployment, ShatterveilAlwaysRejectsSentinel) {
    GameSession session = makeSession(sentinelConfig(), 50);
    EXPECT_EQ(sentinelCount(session), 0);
}

TEST(SentinelDeployment, DoesNotAppearInCourierEncounter) {
    GameplayConfig config = sentinelConfig(39);
    config.courier.enabled = true;
    GameSession session = makeSession(config, 39);
    ASSERT_TRUE(session.courier().alive);
    EXPECT_EQ(sentinelCount(session), 0);
}

TEST(SentinelDeployment, DisabledFeatureUsesValidFallbackEnemy) {
    GameplayConfig config = sentinelConfig();
    config.featuresSentinel = false;  // authored definition still present
    GameSession session = makeSession(config, 40);
    EXPECT_EQ(sentinelCount(session), 0);
    int lancers = 0;
    for (const Enemy& enemy : session.enemies().enemies()) {
        if (enemy.alive && enemy.archetype == EnemyArchetype::Lancer) {
            ++lancers;
        }
    }
    EXPECT_EQ(lancers, 1);
    EXPECT_EQ(session.pendingFormations(), 0);  // test config has no ordinary formations
}

TEST(SentinelDeployment, RespectsChapterSpecificActiveLimit) {
    EXPECT_EQ(sentinelCount(makeSession(sentinelConfig(), 60)), 1);
    EXPECT_EQ(sentinelCount(makeSession(sentinelConfig(), 70)), 2);
    EXPECT_EQ(sentinelCount(makeSession(sentinelConfig(), 100)), 3);
}

TEST(SentinelDeployment, UsesAuthoredChapterHpWithoutWaveDoubleScaling) {
    GameSession session = makeSession(sentinelConfig(), 40);
    Enemy* sentinel = firstSentinel(session);
    ASSERT_NE(sentinel, nullptr);
    EXPECT_EQ(sentinel->maxHealth, 169);  // 125 * 1.35, not 1.35 * (1 + 0.15*39)
    EXPECT_EQ(sentinel->scoreValue, 450);
    GameSession late = makeSession(sentinelConfig(), 100);
    Enemy* advanced = firstSentinel(late);
    ASSERT_NE(advanced, nullptr);
    EXPECT_EQ(advanced->maxHealth, 278);  // 125 * 2.22
}

TEST(SentinelMovement, StationaryConfigurationHoldsAnchor) {
    GameSession session = makeSession(sentinelConfig(), 40);
    step(session, 120);
    Enemy* sentinel = firstSentinel(session);
    ASSERT_NE(sentinel, nullptr);
    EXPECT_EQ(sentinel->sentinelState, SentinelState::Anchored);
    const glm::vec2 anchor = sentinel->position;
    step(session, 180);
    ASSERT_NE(firstSentinel(session), nullptr);
    EXPECT_NEAR(firstSentinel(session)->position.x, anchor.x, 0.001f);
    EXPECT_NEAR(firstSentinel(session)->position.y, anchor.y, 0.001f);
    EXPECT_NEAR(anchor.y, 4.5f, 0.001f);  // 25% from the top edge
}

TEST(SentinelMovement, PatrolConfigurationRespectsAuthoredBounds) {
    GameplayConfig config = sentinelConfig();
    config.sentinel.burst.cycleDuration = 100.0f;  // isolate movement from the attack cycle
    GameSession session = makeSession(config, 60);
    step(session, 130);  // wait out the aerial entry
    Enemy* sentinel = firstSentinel(session);
    ASSERT_NE(sentinel, nullptr);
    EXPECT_TRUE(sentinel->patrol);
    EXPECT_EQ(sentinel->sentinelState, SentinelState::Patrolling);
    float minX = sentinel->position.x;
    float maxX = sentinel->position.x;
    for (int frame = 0; frame < 900; ++frame) {
        step(session, 1);
        sentinel = firstSentinel(session);
        ASSERT_NE(sentinel, nullptr);
        minX = std::min(minX, sentinel->position.x);
        maxX = std::max(maxX, sentinel->position.x);
        EXPECT_LE(sentinel->position.y, 4.5f + 0.001f);
    }
    EXPECT_GE(minX, -2.75f - 0.001f);
    EXPECT_LE(maxX, 2.75f + 0.001f);
    EXPECT_GT(maxX - minX, 3.0f);  // actually patrolled, not frozen
}

TEST(SentinelArmor, ArmorRotatesIndependentlyOfBody) {
    GameSession session = makeSession(sentinelConfig(), 40);
    step(session, 120);
    Enemy* sentinel = firstSentinel(session);
    ASSERT_NE(sentinel, nullptr);
    const float initialAngle = sentinel->armorAngle;
    step(session, 30);
    ASSERT_NE(firstSentinel(session), nullptr);
    EXPECT_NE(firstSentinel(session)->armorAngle, initialAngle);
    EXPECT_NEAR(firstSentinel(session)->position.x, 0.0f, 0.001f);
}

TEST(SentinelArmor, ProtectedArcCoversOneHundredTenDegrees) {
    GameSession session = makeSession(sentinelConfig(), 40);
    Enemy* sentinel = firstSentinel(session);
    ASSERT_NE(sentinel, nullptr);
    harden(sentinel);
    sentinel->armorAngle = -90.0f;  // plate faces down toward the player
    EXPECT_EQ(hitSentinel(session, *firstSentinel(session), 100, -40.0f, ShotVisual::Bolt), 30);
    Enemy* again = firstSentinel(session);
    ASSERT_NE(again, nullptr);
    again->armorAngle = -90.0f;
    EXPECT_EQ(hitSentinel(session, *again, 100, -30.0f, ShotVisual::Bolt), 100);
}

TEST(SentinelArmor, ProtectedDirectDamageIsReducedToThirtyPercent) {
    GameSession session = makeSession(sentinelConfig(), 40);
    EXPECT_FLOAT_EQ(session.config().sentinel.armor.protectedDamageMultiplier, 0.30f);
    Enemy* sentinel = firstSentinel(session);
    harden(sentinel);
    sentinel->armorAngle = -90.0f;
    EXPECT_EQ(hitSentinel(session, *firstSentinel(session), 100, -90.0f, ShotVisual::Bolt), 30);
    const GameEvent* blocked = findEvent(session, GameEventType::SentinelArmorBlocked);
    ASSERT_NE(blocked, nullptr);
    EXPECT_EQ(blocked->value, 70);
    EXPECT_EQ(blocked->archetype, kSentinelDefinitionId);
}

TEST(SentinelArmor, UnprotectedHitDealsFullDamage) {
    GameSession session = makeSession(sentinelConfig(), 40);
    Enemy* sentinel = firstSentinel(session);
    harden(sentinel);
    sentinel->armorAngle = 90.0f;  // plate faces away
    EXPECT_EQ(hitSentinel(session, *firstSentinel(session), 100, -90.0f, ShotVisual::Bolt), 100);
    EXPECT_EQ(countEvents(session, GameEventType::SentinelArmorBlocked), 0);
}

TEST(SentinelArmor, ProtectedDamageNeverFallsBelowOne) {
    GameSession session = makeSession(sentinelConfig(), 40);
    Enemy* sentinel = firstSentinel(session);
    harden(sentinel);
    sentinel->armorAngle = -90.0f;
    EXPECT_EQ(hitSentinel(session, *firstSentinel(session), 1, -90.0f, ShotVisual::Bolt), 1);
}

TEST(SentinelArmor, PrismLancePartiallyBypassesArmor) {
    GameSession session = makeSession(sentinelConfig(), 40);
    Enemy* sentinel = firstSentinel(session);
    harden(sentinel);
    sentinel->armorAngle = -90.0f;
    EXPECT_EQ(hitSentinel(session, *firstSentinel(session), 100, -90.0f, ShotVisual::Lance), 70);
}

TEST(SentinelArmor, CinderMortarSplashUsesProtectedSplashMultiplier) {
    GameSession session = makeSession(sentinelConfig(), 70);
    Enemy* first = firstSentinel(session);
    Enemy* second = firstSentinel(session, 1);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);
    harden(first);
    harden(second);
    first->armorAngle = -90.0f;
    second->armorAngle = -180.0f;  // faces the splash origin on its left
    second->position = first->position + glm::vec2{2.0f, 0.0f};
    Projectile shot = makeShot(first->position + glm::vec2{0.0f, -0.5f}, 100,
                               ShotVisual::Mortar);
    shot.splashRadius = 2.5f;
    shot.splashDamageScale = 1.0f;
    session.projectiles().spawn(shot);
    step(session, 1);
    int secondary = -1;
    for (const GameEvent& event : session.events()) {
        if (event.type == GameEventType::EnemyHit &&
            event.archetype == static_cast<int>(EnemyArchetype::Sentinel)) {
            secondary = event.value;  // last Sentinel hit is the splash victim
        }
    }
    EXPECT_EQ(secondary, 80);
}

TEST(SentinelArmor, ArcCoilSecondaryHitUsesProtectedChainMultiplier) {
    GameSession session = makeSession(sentinelConfig(), 70);
    Enemy* first = firstSentinel(session);
    Enemy* second = firstSentinel(session, 1);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);
    harden(first);
    harden(second);
    first->armorAngle = -90.0f;
    second->armorAngle = -180.0f;
    second->position = first->position + glm::vec2{2.0f, 0.0f};
    Projectile shot = makeShot(first->position + glm::vec2{0.0f, -0.5f}, 100, ShotVisual::Arc);
    shot.chainCount = 1;
    shot.chainRange = 3.0f;
    shot.chainDamageScale = 1.0f;
    session.projectiles().spawn(shot);
    step(session, 1);
    int chained = -1;
    for (const GameEvent& event : session.events()) {
        if (event.type == GameEventType::EnemyHit &&
            event.archetype == static_cast<int>(EnemyArchetype::Sentinel)) {
            chained = event.value;
        }
    }
    EXPECT_EQ(chained, 85);
}

TEST(SentinelArmor, ArmorDoesNotReflectProjectiles) {
    GameSession session = makeSession(sentinelConfig(), 40);
    Enemy* sentinel = firstSentinel(session);
    harden(sentinel);
    sentinel->armorAngle = -90.0f;
    const int before = static_cast<int>(session.enemyShots().activeCount());
    hitSentinel(session, *firstSentinel(session), 100, -90.0f, ShotVisual::Bolt);
    EXPECT_EQ(static_cast<int>(session.enemyShots().activeCount()), before);
}

TEST(SentinelBurst, BurstFiresExactlyThreeShots) {
    GameSession session = makeSession(sentinelConfig(), 40);
    step(session, 120);  // finish entry, then wait for the charge
    const int eventsBefore = static_cast<int>(session.events().size());
    stepUntilCharging(session);
    ASSERT_NE(findEvent(session, GameEventType::SentinelBurstCharging), nullptr);
    step(session, 60);  // 1 s: 0.55 telegraph + two 0.16 spacings
    int shots = 0;
    for (std::size_t i = static_cast<std::size_t>(eventsBefore); i < session.events().size(); ++i) {
        if (session.events()[i].type == GameEventType::EnemyShot &&
            session.events()[i].archetype == static_cast<int>(EnemyArchetype::Sentinel)) {
            ++shots;
        }
    }
    EXPECT_EQ(shots, 3);
}

TEST(SentinelBurst, BurstUsesCapturedAimPoint) {
    GameSession session = makeSession(sentinelConfig(), 40);
    step(session, 120);
    stepUntilCharging(session);
    const glm::vec2 captured = session.player(0).position();
    Inputs move{};
    move[0].move = {1.0f, 0.0f};
    step(session, 24, move);  // the player moves during the sensor charge
    EXPECT_GT(session.player(0).position().x, captured.x + 0.5f);
    const std::size_t before = session.events().size();
    step(session, 35);
    glm::vec2 firstDirection{0.0f, 0.0f};
    int shots = 0;
    for (const EnemyShot& shot : session.enemyShots().shots()) {
        if (shot.alive && shot.archetype == static_cast<int>(EnemyArchetype::Sentinel)) {
            const glm::vec2 direction = glm::normalize(shot.velocity);
            if (shots == 0) {
                firstDirection = direction;
            } else {
                EXPECT_NEAR(direction.x, firstDirection.x, 0.02f);
                EXPECT_NEAR(direction.y, firstDirection.y, 0.02f);
            }
            ++shots;
        }
    }
    EXPECT_GE(shots, 3);
    const glm::vec2 expected = glm::normalize(captured - firstSentinel(session)->position);
    EXPECT_NEAR(firstDirection.x, expected.x, 0.05f);
    EXPECT_NEAR(firstDirection.y, expected.y, 0.05f);
    (void)before;
}

TEST(SentinelBurst, ArmorOpensAfterFinalBurstShotAndVentsOneSecond) {
    GameSession session = makeSession(sentinelConfig(), 40);
    step(session, 120);
    stepUntilCharging(session);
    step(session, 60);
    Enemy* sentinel = firstSentinel(session);
    ASSERT_NE(sentinel, nullptr);
    EXPECT_EQ(sentinel->sentinelState, SentinelState::Venting);
    EXPECT_GT(sentinel->ventRemaining, 0.85f);  // 1.0 s minus the current tick
    const GameEvent* exposed = findEvent(session, GameEventType::SentinelArmorExposed);
    ASSERT_NE(exposed, nullptr);
    EXPECT_EQ(exposed->value, 1000);
    // A hit during exposure is not reduced even though the plate angle still faces down.
    sentinel->armorAngle = -90.0f;
    EXPECT_EQ(hitSentinel(session, *firstSentinel(session), 100, -90.0f, ShotVisual::Bolt), 100);
    step(session, 62);
    ASSERT_NE(firstSentinel(session), nullptr);
    EXPECT_EQ(firstSentinel(session)->sentinelState, SentinelState::Anchored);
    EXPECT_LE(firstSentinel(session)->ventRemaining, 0.0f);
}

TEST(SentinelBurst, ShotBudgetDefersEntireBurst) {
    GameSession session = makeSession(sentinelConfig(), 40);
    step(session, 120);
    EnemyShot dummy;
    dummy.position = {0.0f, 8.0f};  // inside the playfield so the budget stays full
    dummy.velocity = {0.0f, 0.0f};
    const std::size_t capacity = session.enemyShots().capacity();
    for (std::size_t i = 2; i < capacity; ++i) {  // leave only two free slots
        ASSERT_TRUE(session.enemyShots().spawn(dummy));
    }
    stepUntilCharging(session);
    const std::size_t before = session.events().size();
    step(session, 60);
    int shots = 0;
    for (std::size_t i = before; i < session.events().size(); ++i) {
        if (session.events()[i].type == GameEventType::EnemyShot &&
            session.events()[i].archetype == static_cast<int>(EnemyArchetype::Sentinel)) {
            ++shots;
        }
    }
    EXPECT_EQ(shots, 0);
    Enemy* sentinel = firstSentinel(session);
    ASSERT_NE(sentinel, nullptr);
    EXPECT_EQ(sentinel->sentinelState, SentinelState::Aiming);
    EXPECT_EQ(sentinel->burstRemaining, 0);
    // Free three slots: the full burst fires without a replacement telegraph.
    for (std::size_t i = 0; i < capacity; ++i) {
        if (session.enemyShots().shots()[i].alive) {
            session.enemyShots().retire(i);
            if (i >= capacity - 3) {
                break;
            }
        }
    }
    std::size_t freed = 0;
    for (std::size_t i = 0; i < capacity && freed < 3; ++i) {
        if (session.enemyShots().shots()[i].alive) {
            session.enemyShots().retire(i);
            ++freed;
        }
    }
    step(session, 24);  // three shots spaced 0.16 s apart
    shots = 0;
    for (std::size_t i = before; i < session.events().size(); ++i) {
        if (session.events()[i].type == GameEventType::EnemyShot &&
            session.events()[i].archetype == static_cast<int>(EnemyArchetype::Sentinel)) {
            ++shots;
        }
    }
    EXPECT_EQ(shots, 3);
}

TEST(SentinelElite, UsesExistingEliteModifiers) {
    GameplayConfig config = sentinelConfig();
    config.sentinel.eliteChance = 1.0f;
    GameSession session = makeSession(config, 40);
    Enemy* sentinel = firstSentinel(session);
    ASSERT_NE(sentinel, nullptr);
    EXPECT_TRUE(sentinel->elite);
    EXPECT_EQ(sentinel->maxHealth, 295);  // round(125 * 1.35 * 1.75)
    EXPECT_EQ(sentinel->scoreValue, 900);
    EXPECT_FLOAT_EQ(sentinel->fireRateScale, 1.12f);
}

TEST(SentinelElite, PreservesArmorTelegraphAndVulnerabilityWindow) {
    GameplayConfig config = sentinelConfig();
    config.sentinel.eliteChance = 1.0f;
    GameSession session = makeSession(config, 40);
    Enemy* sentinel = firstSentinel(session);
    ASSERT_NE(sentinel, nullptr);
    EXPECT_FLOAT_EQ(session.config().sentinel.armor.arcDegrees, 110.0f);
    EXPECT_FLOAT_EQ(session.config().sentinel.armor.ventDuration, 1.0f);
    step(session, 120);
    stepUntilCharging(session);
    const GameEvent* charge = findEvent(session, GameEventType::SentinelBurstCharging);
    ASSERT_NE(charge, nullptr);
    EXPECT_EQ(charge->value, 550);  // elite fire rate never shortens the warning
    step(session, 60);
    sentinel = firstSentinel(session);
    ASSERT_NE(sentinel, nullptr);
    EXPECT_GT(sentinel->ventRemaining, 0.85f);
}

TEST(SentinelLocalization, ShippedCatalogsHaveMatchingKeys) {
    GameplayConfig config;
    std::string error;
    ASSERT_TRUE(GameplayConfig::loadFromFile(findRepoPath("assets/data/gameplay.json"), &config,
                                             &error));
    EXPECT_EQ(config.sentinel.nameKey, "ENEMY_SENTINEL");
    const auto path = findRepoPath("assets/localization/en/strings.json");
    const auto fa = findRepoPath("assets/localization/fa/strings.json");
    ASSERT_FALSE(path.empty());
    ASSERT_FALSE(fa.empty());
    for (const auto& candidate : {path, fa}) {
        std::ifstream file(candidate);
        ASSERT_TRUE(file.good());
        const std::string text((std::istreambuf_iterator<char>(file)),
                               std::istreambuf_iterator<char>());
        EXPECT_NE(text.find("ENEMY_SENTINEL"), std::string::npos);
        EXPECT_NE(text.find("HUD_SENTINEL_EXPOSED"), std::string::npos);
    }
}
