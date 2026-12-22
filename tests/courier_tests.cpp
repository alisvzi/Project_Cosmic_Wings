#include <gtest/gtest.h>

#include "gameplay/Campaign.h"
#include "gameplay/Courier.h"
#include "gameplay/GameSession.h"
#include "gameplay/GameplayConfig.h"
#include "gameplay/Hazard.h"
#include "gameplay/Weapon.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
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

void stepUntilElapsed(GameSession& session, float seconds, int maxFrames = 6000) {
    int frames = 0;
    while (session.courier().elapsed < seconds && frames < maxFrames) {
        step(session, 1);
        ++frames;
    }
}

void stepUntilWave(GameSession& session, int wave, int maxFrames = 6000) {
    int frames = 0;
    while (session.wave() < wave && frames < maxFrames) {
        step(session, 1);
        ++frames;
    }
}

/// Bonus encounters enabled, no formations, no charity pickups, no random
/// drops and a long intermission so the encounter wave stays in place.
GameplayConfig courierConfig() {
    GameplayConfig config = GameplayConfig::defaults();
    config.rules.initialInvulnerability = 0.0f;
    config.rules.respawnInvulnerability = 0.0f;
    config.wave.clearDelay = 100.0f;
    config.wave.clearBonus = 0;
    config.pickups.dropChance = 0.0f;
    config.pickups.charityBatch = 0;
    config.courier.enabled = true;
    config.courier.phase6bEnabled = false;
    config.supplyRun.enabled = true;
    config.wave.formations.clear();
    return config;
}

HazardProfile makeProfile(const char* id, float density, float speedMin, float speedMax, float big,
                          float small, float fragment, HazardMovement movement) {
    HazardProfile profile;
    profile.id = id;
    profile.density = density;
    profile.speedMin = speedMin;
    profile.speedMax = speedMax;
    profile.mixBig = big;
    profile.mixSmall = small;
    profile.mixFragment = fragment;
    profile.tempCold = 1.0f;
    profile.tempEmber = 0.0f;
    profile.tempSolar = 0.0f;
    profile.movement = movement;
    profile.angleMinDeg = 0.0f;
    profile.angleMaxDeg = 0.0f;
    return profile;
}

Projectile makeShot(glm::vec2 position, int damage, int pierce = 1, float radius = 0.3f) {
    Projectile shot;
    shot.position = position;
    shot.velocity = {0.0f, 0.0f};
    shot.radius = radius;
    shot.lifetime = 2.4f;
    shot.damage = damage;
    shot.owner = 0;
    shot.pierce = pierce;
    shot.splashRadius = 0.0f;
    shot.splashDamageScale = 1.0f;
    shot.chainCount = 0;
    shot.chainRange = 0.0f;
    shot.chainDamageScale = 1.0f;
    return shot;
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

int countCourierShotEvents(const GameSession& session) {
    int count = 0;
    for (const GameEvent& event : session.events()) {
        if (event.type == GameEventType::EnemyShot &&
            event.archetype == static_cast<int>(kCourierShotArchetype)) {
            ++count;
        }
    }
    return count;
}

int countAlivePickups(const GameSession& session, PickupType type) {
    int count = 0;
    for (const Pickup& pickup : session.pickups().pickups()) {
        if (pickup.alive && pickup.type == type) {
            ++count;
        }
    }
    return count;
}

int countAlivePickups(const GameSession& session) {
    int count = 0;
    for (const Pickup& pickup : session.pickups().pickups()) {
        if (pickup.alive) {
            ++count;
        }
    }
    return count;
}

std::vector<Pickup> alivePickups(const GameSession& session, PickupType type) {
    std::vector<Pickup> result;
    for (const Pickup& pickup : session.pickups().pickups()) {
        if (pickup.alive && pickup.type == type) {
            result.push_back(pickup);
        }
    }
    return result;
}

int countAliveEnemyShots(const GameSession& session) {
    int count = 0;
    for (const EnemyShot& shot : session.enemyShots().shots()) {
        if (shot.alive) {
            ++count;
        }
    }
    return count;
}

int countAliveCourierShots(const GameSession& session) {
    int count = 0;
    for (const EnemyShot& shot : session.enemyShots().shots()) {
        if (shot.alive && shot.archetype == kCourierShotArchetype) {
            ++count;
        }
    }
    return count;
}

const EnemyShot* findAliveCourierShot(const GameSession& session) {
    for (const EnemyShot& shot : session.enemyShots().shots()) {
        if (shot.alive && shot.archetype == kCourierShotArchetype) {
            return &shot;
        }
    }
    return nullptr;
}

const Enemy* findAliveEscort(const GameSession& session) {
    for (const Enemy& enemy : session.enemies().enemies()) {
        if (enemy.alive && enemy.escort) {
            return &enemy;
        }
    }
    return nullptr;
}

}  // namespace

// --- Statistics, names and campaign mapping ---------------------------------

TEST(CourierStats, DefaultChaptersMatchDesign) {
    const std::vector<CourierChapterStats> chapters = defaultCourierChapters();
    ASSERT_EQ(chapters.size(), 9u);
    const int expectedChapters[9] = {1, 2, 3, 4, 6, 7, 8, 9, 10};
    const int expectedHp[9] = {160, 180, 210, 245, 310, 355, 410, 470, 540};
    const int expectedScore[9] = {750, 850, 1000, 1200, 1500, 1750, 2000, 2300, 2700};
    const float expectedSpeed[9] = {0.90f, 0.94f, 0.98f, 1.00f,
                                    1.04f, 1.08f, 1.12f, 1.16f, 1.20f};
    const float expectedInterval[9] = {3.2f, 3.1f, 3.0f, 2.8f, 2.7f,
                                       2.6f, 2.5f, 2.4f, 2.3f};
    const std::size_t expectedEscorts[9] = {0, 0, 1, 2, 1, 2, 2, 2, 1};
    for (int i = 0; i < 9; ++i) {
        SCOPED_TRACE(expectedChapters[i]);
        EXPECT_EQ(chapters[static_cast<std::size_t>(i)].chapter, expectedChapters[i]);
        EXPECT_EQ(chapters[static_cast<std::size_t>(i)].health, expectedHp[i]);
        EXPECT_EQ(chapters[static_cast<std::size_t>(i)].score, expectedScore[i]);
        EXPECT_FLOAT_EQ(chapters[static_cast<std::size_t>(i)].pathSpeedMultiplier,
                        expectedSpeed[i]);
        EXPECT_FLOAT_EQ(chapters[static_cast<std::size_t>(i)].shotInterval,
                        expectedInterval[i]);
        EXPECT_EQ(chapters[static_cast<std::size_t>(i)].escorts.size(), expectedEscorts[i]);
    }
    EXPECT_EQ(chapters[2].escorts[0], EnemyArchetype::Drone);
    EXPECT_EQ(chapters[3].escorts[0], EnemyArchetype::Drone);
    EXPECT_EQ(chapters[3].escorts[1], EnemyArchetype::Drone);
    EXPECT_EQ(chapters[4].escorts[0], EnemyArchetype::Weaver);
    EXPECT_EQ(chapters[5].escorts[0], EnemyArchetype::Drone);
    EXPECT_EQ(chapters[5].escorts[1], EnemyArchetype::Drone);
    EXPECT_EQ(chapters[6].escorts[0], EnemyArchetype::Weaver);
    EXPECT_EQ(chapters[6].escorts[1], EnemyArchetype::Drone);
    EXPECT_EQ(chapters[7].escorts[0], EnemyArchetype::Weaver);
    EXPECT_EQ(chapters[7].escorts[1], EnemyArchetype::Weaver);
    EXPECT_EQ(chapters[8].escorts[0], EnemyArchetype::Lancer);
}

TEST(CourierStats, LookupProhibitsChapterFive) {
    const CourierConfig config;
    ASSERT_NE(config.statsForChapter(1), nullptr);
    EXPECT_EQ(config.statsForChapter(1)->health, 160);
    EXPECT_EQ(config.statsForChapter(1)->score, 750);
    ASSERT_NE(config.statsForChapter(10), nullptr);
    EXPECT_EQ(config.statsForChapter(10)->health, 540);
    EXPECT_EQ(config.statsForChapter(5), nullptr);
    EXPECT_EQ(config.statsForChapter(0), nullptr);
    EXPECT_EQ(config.statsForChapter(11), nullptr);
    CourierConfig empty;
    empty.chapters.clear();
    EXPECT_EQ(empty.statsForChapter(1), nullptr);
}

TEST(CourierNames, NamesAndPickupParsing) {
    EXPECT_STREQ(encounterKindName(EncounterKind::None), "none");
    EXPECT_STREQ(encounterKindName(EncounterKind::Courier), "courier");
    EXPECT_STREQ(encounterKindName(EncounterKind::SupplyRun), "supply_run");
    EXPECT_STREQ(courierStateName(CourierState::Entering), "entering");
    EXPECT_STREQ(courierStateName(CourierState::Traverse), "traverse");
    EXPECT_STREQ(courierStateName(CourierState::Return), "return");
    EXPECT_STREQ(courierStateName(CourierState::Evade), "evade");
    EXPECT_STREQ(courierStateName(CourierState::EscapeWarning), "escape_warning");
    EXPECT_STREQ(courierStateName(CourierState::Escaping), "escaping");
    EXPECT_STREQ(courierStateName(CourierState::Resolved), "resolved");

    PickupType type = PickupType::StarCore;
    ASSERT_TRUE(parsePickupTypeName("star_core", &type));
    EXPECT_EQ(type, PickupType::StarCore);
    ASSERT_TRUE(parsePickupTypeName("weapon_beacon", &type));
    EXPECT_EQ(type, PickupType::WeaponBeacon);
    EXPECT_FALSE(parsePickupTypeName("shield", &type));
    EXPECT_FALSE(parsePickupTypeName("", &type));
    EXPECT_TRUE(parsePickupTypeName("star_core", nullptr));
    EXPECT_FALSE(parsePickupTypeName("weapon_beacon_2", nullptr));
}

TEST(Campaign, WaveToChapterAndLocalWave) {
    EXPECT_EQ(kCampaignChapters, 10);
    EXPECT_EQ(kWavesPerChapter, 10);
    EXPECT_EQ(kCourierLocalWave, 9);
    EXPECT_EQ(kHazardOnlyChapter, 5);
    EXPECT_EQ(campaignChapterForWave(1), 1);
    EXPECT_EQ(campaignChapterForWave(9), 1);
    EXPECT_EQ(campaignChapterForWave(10), 1);
    EXPECT_EQ(campaignChapterForWave(11), 2);
    EXPECT_EQ(campaignChapterForWave(41), 5);
    EXPECT_EQ(campaignChapterForWave(49), 5);
    EXPECT_EQ(campaignChapterForWave(50), 5);
    EXPECT_EQ(campaignChapterForWave(51), 6);
    EXPECT_EQ(campaignChapterForWave(89), 9);
    EXPECT_EQ(campaignChapterForWave(91), 10);
    EXPECT_EQ(campaignChapterForWave(100), 10);
    EXPECT_EQ(campaignChapterForWave(101), 10);
    EXPECT_EQ(campaignChapterForWave(1000), 10);
    EXPECT_EQ(campaignChapterForWave(0), 1);
    EXPECT_EQ(campaignChapterForWave(-5), 1);

    EXPECT_EQ(campaignLocalWave(1), 1);
    EXPECT_EQ(campaignLocalWave(9), 9);
    EXPECT_EQ(campaignLocalWave(10), 10);
    EXPECT_EQ(campaignLocalWave(11), 1);
    EXPECT_EQ(campaignLocalWave(19), 9);
    EXPECT_EQ(campaignLocalWave(49), 9);
    EXPECT_EQ(campaignLocalWave(89), 9);
    EXPECT_EQ(campaignLocalWave(109), 9);
    EXPECT_EQ(campaignLocalWave(0), 1);
    EXPECT_EQ(campaignLocalWave(-3), 1);
}

// --- Configuration ----------------------------------------------------------

TEST(CourierConfig, ShippedJsonMatchesBuiltInDefaults) {
    const std::filesystem::path path = findRepoPath("assets/data/gameplay.json");
    ASSERT_FALSE(path.empty());
    GameplayConfig config;
    std::string error;
    ASSERT_TRUE(GameplayConfig::loadFromFile(path, &config, &error)) << error;

    const CourierConfig& courier = config.courier;
    EXPECT_TRUE(courier.enabled);
    EXPECT_FALSE(courier.phase6bEnabled);
    EXPECT_FLOAT_EQ(courier.radius, 0.525f);
    EXPECT_FLOAT_EQ(courier.visualWidth, 1.55f);
    EXPECT_FLOAT_EQ(courier.visualHeight, 1.35f);
    EXPECT_FLOAT_EQ(courier.travelSpeed, 4.625f);
    EXPECT_FLOAT_EQ(courier.escapeDeadline, 18.0f);
    EXPECT_FLOAT_EQ(courier.exitDuration, 1.5f);
    EXPECT_FLOAT_EQ(courier.escapeWarning, 3.0f);
    EXPECT_FLOAT_EQ(courier.initialFireDelay, 2.0f);
    EXPECT_FLOAT_EQ(courier.shotSpeed, 5.5f);
    EXPECT_FLOAT_EQ(courier.aimTelegraph, 0.30f);
    EXPECT_FLOAT_EQ(courier.shotInterval, 3.0f);
    EXPECT_EQ(courier.shotDamage, 10);
    EXPECT_FLOAT_EQ(courier.coopHealthScale, 1.45f);
    EXPECT_FLOAT_EQ(courier.rewardWindow, 3.0f);
    EXPECT_FLOAT_EQ(courier.rewardCoreDelay, 0.65f);

    const std::vector<CourierChapterStats> defaults = defaultCourierChapters();
    ASSERT_EQ(courier.chapters.size(), defaults.size());
    for (std::size_t i = 0; i < defaults.size(); ++i) {
        SCOPED_TRACE(defaults[i].chapter);
        const CourierChapterStats& want = defaults[i];
        const CourierChapterStats& got = courier.chapters[i];
        EXPECT_EQ(got.chapter, want.chapter);
        EXPECT_EQ(got.health, want.health);
        EXPECT_EQ(got.score, want.score);
        EXPECT_FLOAT_EQ(got.pathSpeedMultiplier, want.pathSpeedMultiplier);
        EXPECT_FLOAT_EQ(got.shotInterval, want.shotInterval);
        ASSERT_EQ(got.escorts.size(), want.escorts.size());
        for (std::size_t e = 0; e < want.escorts.size(); ++e) {
            EXPECT_EQ(got.escorts[e], want.escorts[e]);
        }
    }

    const SupplyRunConfig& run = config.supplyRun;
    EXPECT_TRUE(run.enabled);
    EXPECT_FLOAT_EQ(run.duration, 14.0f);
    EXPECT_FLOAT_EQ(run.hazardDensityMultiplier, 0.45f);
    EXPECT_EQ(run.maxHazards, 10);
    EXPECT_FALSE(run.allowBigAsteroids);
    EXPECT_FALSE(run.allowRandomDrops);
    EXPECT_FALSE(run.allowEnemies);
    EXPECT_FLOAT_EQ(run.coopExtraCoreTime, 7.5f);
    ASSERT_EQ(run.deliveries.size(), 3u);
    EXPECT_FLOAT_EQ(run.deliveries[0].time, 1.5f);
    EXPECT_EQ(run.deliveries[0].pickup, PickupType::StarCore);
    EXPECT_FLOAT_EQ(run.deliveries[1].time, 5.5f);
    EXPECT_EQ(run.deliveries[1].pickup, PickupType::WeaponBeacon);
    EXPECT_FLOAT_EQ(run.deliveries[2].time, 9.5f);
    EXPECT_EQ(run.deliveries[2].pickup, PickupType::StarCore);
}

TEST(CourierConfig, RejectsMalformedJsonAndNormalisesValidInput) {
    GameplayConfig config;
    std::string error;
    EXPECT_FALSE(GameplayConfig::loadFromJson(R"({"courier": 5})", &config, &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(R"({"courier": {"enabled": "yes"}})", &config,
                                              &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(R"({"courier": {"chapters": []}})", &config,
                                              &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"courier": {"chapters": [{"chapter": 11, "hp": 10, "score": 5,)"
        R"( "pathSpeedMultiplier": 1.0, "shotInterval": 1.0}]}})",
        &config, &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"courier": {"chapters": [{"chapter": 1, "hp": 10, "score": 5,)"
        R"( "pathSpeedMultiplier": 1.0, "shotInterval": 1.0},)"
        R"( {"chapter": 1, "hp": 20, "score": 5,)"
        R"( "pathSpeedMultiplier": 1.0, "shotInterval": 1.0}]}})",
        &config, &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"courier": {"chapters": [{"chapter": 1, "hp": 0, "score": 5,)"
        R"( "pathSpeedMultiplier": 1.0, "shotInterval": 1.0}]}})",
        &config, &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"courier": {"chapters": [{"chapter": 1, "hp": 10, "score": 5,)"
        R"( "pathSpeedMultiplier": 0.0, "shotInterval": 1.0}]}})",
        &config, &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"courier": {"chapters": [{"chapter": 1, "hp": 10, "score": 5,)"
        R"( "pathSpeedMultiplier": 1.0, "shotInterval": 1.0, "escorts": ["mothership"]}]}})",
        &config, &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"courier": {"chapters": [{"chapter": 1, "hp": 10, "score": 5,)"
        R"( "pathSpeedMultiplier": 1.0, "shotInterval": 1.0, "escorts": "drone"}]}})",
        &config, &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(R"({"supplyRun": []})", &config, &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(R"({"supplyRun": {"deliveries": []}})", &config,
                                              &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"supplyRun": {"deliveries": [{"time": 1.0, "pickup": "shield"}]}})", &config,
        &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"supplyRun": {"deliveries": [{"time": "soon", "pickup": "star_core"}]}})", &config,
        &error));

    ASSERT_TRUE(GameplayConfig::loadFromJson(
        R"({"courier": {"enabled": true, "radius": 99.0, "escapeWarning": 50.0,)"
        R"( "shotDamage": -5, "rewardCoreDelay": 50.0,)"
        R"( "chapters": [{"chapter": 2, "hp": 100, "score": 500,)"
        R"( "pathSpeedMultiplier": 1.0, "shotInterval": 2.0,)"
        R"( "escorts": ["weaver", "drone"]}]},)"
        R"( "supplyRun": {"duration": 10.0, "maxHazards": 999, "hazardDensityMultiplier": 9.0,)"
        R"( "deliveries": [{"time": 8.0, "pickup": "weapon_beacon"},)"
        R"( {"time": 2.0, "pickup": "star_core"}, {"time": 12.0, "pickup": "star_core"}]}})",
        &config, &error))
        << error;
    EXPECT_TRUE(config.courier.enabled);
    EXPECT_FLOAT_EQ(config.courier.radius, 5.0f);
    EXPECT_FLOAT_EQ(config.courier.escapeWarning, 18.0f);  // clamped to the deadline
    EXPECT_EQ(config.courier.shotDamage, 0);
    EXPECT_FLOAT_EQ(config.courier.rewardCoreDelay, 10.0f);
    ASSERT_EQ(config.courier.chapters.size(), 1u);
    EXPECT_EQ(config.courier.chapters[0].chapter, 2);
    ASSERT_EQ(config.courier.chapters[0].escorts.size(), 2u);
    EXPECT_EQ(config.courier.chapters[0].escorts[0], EnemyArchetype::Weaver);
    EXPECT_EQ(config.courier.chapters[0].escorts[1], EnemyArchetype::Drone);

    EXPECT_FLOAT_EQ(config.supplyRun.duration, 10.0f);
    EXPECT_EQ(config.supplyRun.maxHazards, 48);
    EXPECT_FLOAT_EQ(config.supplyRun.hazardDensityMultiplier, 5.0f);
    ASSERT_EQ(config.supplyRun.deliveries.size(), 3u);
    EXPECT_FLOAT_EQ(config.supplyRun.deliveries[0].time, 2.0f);
    EXPECT_EQ(config.supplyRun.deliveries[0].pickup, PickupType::StarCore);
    EXPECT_FLOAT_EQ(config.supplyRun.deliveries[1].time, 8.0f);
    EXPECT_EQ(config.supplyRun.deliveries[1].pickup, PickupType::WeaponBeacon);
    EXPECT_FLOAT_EQ(config.supplyRun.deliveries[2].time, 10.0f);  // clamped to duration
    EXPECT_EQ(config.supplyRun.deliveries[2].pickup, PickupType::StarCore);
}

// --- Eligibility and spawning ------------------------------------------------

TEST(CourierEncounter, SpawnsAtLocalWaveNine) {
    const GameplayConfig config = courierConfig();
    GameSession session;
    session.initialize(config, 1, 9);

    EXPECT_EQ(session.wave(), 9);
    EXPECT_EQ(session.encounterKind(), EncounterKind::Courier);
    EXPECT_TRUE(session.encounterActive());
    EXPECT_EQ(session.encounterChapter(), 1);
    const Courier& c = session.courier();
    EXPECT_TRUE(c.alive);
    EXPECT_FALSE(c.resolved);
    EXPECT_FALSE(c.destroyed);
    EXPECT_FALSE(c.targetable);
    EXPECT_EQ(c.state, CourierState::Entering);
    EXPECT_EQ(c.chapter, 1);
    EXPECT_EQ(c.health, 160);
    EXPECT_EQ(c.maxHealth, 160);
    EXPECT_EQ(c.scoreValue, 750);
    EXPECT_FLOAT_EQ(c.radius, 0.525f);
    EXPECT_FLOAT_EQ(c.visualWidth, 1.55f);
    EXPECT_FLOAT_EQ(c.visualHeight, 1.35f);
    EXPECT_FLOAT_EQ(c.escapeDeadline, 18.0f);
    EXPECT_FLOAT_EQ(c.escapeWarning, 3.0f);
    EXPECT_FLOAT_EQ(c.shotInterval, 3.2f);
    EXPECT_FLOAT_EQ(c.pathSpeedMultiplier, 0.90f);
    EXPECT_FLOAT_EQ(c.shotSpeed, 5.5f);
    EXPECT_FLOAT_EQ(c.aimTelegraphDuration, 0.30f);
    EXPECT_EQ(c.shotDamage, 10);
    EXPECT_FALSE(c.warned);
    EXPECT_FALSE(c.escortsSpawned);
    EXPECT_FALSE(c.rewardReleased);
    EXPECT_TRUE(c.entrySide == -1 || c.entrySide == 1);
    // Enters from the upper corner on the chosen side, just above the top edge.
    const glm::vec2 half = config.tuning.playfieldHalfExtents;
    EXPECT_FLOAT_EQ(c.position.y, half.y + 0.06f * 2.0f * half.y);
    EXPECT_NEAR(std::abs(c.position.x), 12.16f, 1e-3f);
    EXPECT_FLOAT_EQ(c.position.x, c.entryPoint.x);

    ASSERT_EQ(countEvents(session, GameEventType::CourierSpawned), 1);
    const GameEvent* spawned = findEvent(session, GameEventType::CourierSpawned);
    ASSERT_NE(spawned, nullptr);
    EXPECT_EQ(spawned->value, 18000);
    EXPECT_EQ(spawned->archetype, kCourierDefinitionId);

    // Entry pulse: not targetable at the start, targetable after 0.35 s.
    step(session, 1);
    EXPECT_FALSE(session.courier().targetable);
    stepUntilElapsed(session, 0.36f);
    EXPECT_TRUE(session.courier().targetable);
    EXPECT_EQ(session.courier().state, CourierState::Entering);
    EXPECT_EQ(countEvents(session, GameEventType::CourierSpawned), 1);
}

TEST(CourierEncounter, OrdinaryWavesHaveNoEncounter) {
    const GameplayConfig config = courierConfig();
    for (int wave : {1, 5, 8, 10, 18, 20, 50, 51, 100}) {
        SCOPED_TRACE(wave);
        GameSession session;
        session.initialize(config, 1, wave);
        EXPECT_EQ(session.encounterKind(), EncounterKind::None);
        EXPECT_FALSE(session.encounterActive());
        EXPECT_FALSE(session.courier().alive);
        EXPECT_EQ(countEvents(session, GameEventType::CourierSpawned), 0);
        step(session, 60);
        EXPECT_FALSE(session.courier().alive);
        EXPECT_EQ(countEvents(session, GameEventType::CourierSpawned), 0);
    }
}

TEST(CourierEncounter, MasterSwitchDisablesBonusEncounters) {
    GameplayConfig config = courierConfig();
    config.courier.enabled = false;
    for (int wave : {9, 49}) {
        SCOPED_TRACE(wave);
        GameSession session;
        session.initialize(config, 1, wave);
        EXPECT_EQ(session.encounterKind(), EncounterKind::None);
        EXPECT_FALSE(session.encounterActive());
        EXPECT_FALSE(session.courier().alive);
        EXPECT_EQ(session.pendingFormations(), 0);  // wave remains ordinary
    }
}

TEST(CourierEncounter, HigherChaptersUseAuthoredStats) {
    const GameplayConfig config = courierConfig();
    {
        GameSession session;
        session.initialize(config, 1, 19);  // chapter 2
        EXPECT_EQ(session.encounterKind(), EncounterKind::Courier);
        EXPECT_EQ(session.encounterChapter(), 2);
        EXPECT_EQ(session.courier().chapter, 2);
        EXPECT_EQ(session.courier().health, 180);
        EXPECT_EQ(session.courier().scoreValue, 850);
        EXPECT_FLOAT_EQ(session.courier().shotInterval, 3.1f);
    }
    {
        GameSession session;
        session.initialize(config, 1, 89);  // chapter 9
        EXPECT_EQ(session.encounterKind(), EncounterKind::Courier);
        EXPECT_EQ(session.encounterChapter(), 9);
        EXPECT_EQ(session.courier().health, 470);  // no ordinary wave HP scaling
        EXPECT_EQ(session.courier().maxHealth, 470);
        EXPECT_EQ(session.courier().scoreValue, 2300);
        EXPECT_FLOAT_EQ(session.courier().pathSpeedMultiplier, 1.16f);
        EXPECT_FLOAT_EQ(session.courier().shotInterval, 2.4f);
    }
    {
        // Waves past chapter 10 stay on chapter 10 (endless loop clamp).
        GameSession session;
        session.initialize(config, 1, 109);
        EXPECT_EQ(session.encounterKind(), EncounterKind::Courier);
        EXPECT_EQ(session.encounterChapter(), 10);
        EXPECT_EQ(session.courier().health, 540);
        EXPECT_EQ(session.courier().scoreValue, 2700);
    }
}

TEST(CourierEncounter, CooperativeHealthScaleAppliesOnce) {
    const GameplayConfig config = courierConfig();
    GameSession solo;
    solo.initialize(config, 1, 9);
    EXPECT_EQ(solo.courier().maxHealth, 160);

    GameSession coop;
    coop.initialize(config, 2, 9);
    EXPECT_EQ(coop.courier().maxHealth, 232);  // lround(160 * 1.45)
    EXPECT_EQ(coop.courier().health, 232);

    GameSession coopLate;
    coopLate.initialize(config, 2, 89);
    EXPECT_EQ(coopLate.courier().maxHealth, 682);  // lround(470 * 1.45)
}

TEST(CourierEncounter, ChapterFiveUsesSupplyRunFallback) {
    const GameplayConfig config = courierConfig();
    GameSession session;
    session.initialize(config, 1, 49);

    EXPECT_EQ(session.encounterKind(), EncounterKind::SupplyRun);
    EXPECT_TRUE(session.encounterActive());
    EXPECT_EQ(session.encounterChapter(), 5);
    EXPECT_FALSE(session.courier().alive);
    EXPECT_EQ(countEvents(session, GameEventType::CourierSpawned), 0);
    EXPECT_EQ(session.pendingFormations(), 0);
    EXPECT_FLOAT_EQ(session.supplyRunRemaining(), 14.0f);
    EXPECT_FLOAT_EQ(session.supplyRunTime(), 0.0f);

    GameplayConfig noSupply = courierConfig();
    noSupply.supplyRun.enabled = false;
    GameSession none;
    none.initialize(noSupply, 1, 49);
    EXPECT_EQ(none.encounterKind(), EncounterKind::None);
    EXPECT_FALSE(none.encounterActive());
}

TEST(CourierEncounter, NovaBombSelectsSupplyRunOnlyWhenPhase6bEnabled) {
    // Chapter 1: launch a Nova Bomb before local wave 9. With phase 6b enabled
    // the encounter falls back to the Drift Cache.
    GameplayConfig config = courierConfig();
    config.wave.clearDelay = 0.25f;
    config.supplyRun.duration = 0.3f;
    config.courier.phase6bEnabled = true;
    GameSession session;
    session.initialize(config, 1, 8);
    EXPECT_EQ(session.encounterKind(), EncounterKind::None);
    step(session, 1);
    session.notifyNovaBombLaunched();
    stepUntilWave(session, 9);
    ASSERT_EQ(session.wave(), 9);
    EXPECT_EQ(session.encounterKind(), EncounterKind::SupplyRun);
    EXPECT_TRUE(session.encounterActive());
    EXPECT_FALSE(session.courier().alive);
    EXPECT_EQ(countEvents(session, GameEventType::CourierSpawned), 0);

    // The chapter-1 bomb history is reset at the chapter 2 boundary: chapter 2's
    // local wave 9 (wave 19) gets the courier again without a new bomb.
    stepUntilWave(session, 19);
    ASSERT_EQ(session.wave(), 19);
    EXPECT_EQ(session.encounterChapter(), 2);
    EXPECT_EQ(session.encounterKind(), EncounterKind::Courier);
    EXPECT_TRUE(session.courier().alive);
    EXPECT_EQ(countEvents(session, GameEventType::CourierSpawned), 1);
}

TEST(CourierEncounter, NovaBombIgnoredWhenPhase6bDisabledOrAfterSelection) {
    // phase6bEnabled = false: a recorded bomb launch has no effect on wave 9.
    GameplayConfig config = courierConfig();
    config.wave.clearDelay = 0.25f;
    GameSession session;
    session.initialize(config, 1, 8);
    step(session, 1);
    session.notifyNovaBombLaunched();
    stepUntilWave(session, 9);
    ASSERT_EQ(session.wave(), 9);
    EXPECT_EQ(session.encounterKind(), EncounterKind::Courier);

    // Eligibility is evaluated once at wave entry: launching a bomb after the
    // courier was selected does not switch the encounter.
    GameplayConfig armed = courierConfig();
    armed.courier.phase6bEnabled = true;
    GameSession chosen;
    chosen.initialize(armed, 1, 9);
    ASSERT_EQ(chosen.encounterKind(), EncounterKind::Courier);
    chosen.notifyNovaBombLaunched();
    step(chosen, 30);
    EXPECT_EQ(chosen.encounterKind(), EncounterKind::Courier);
    EXPECT_TRUE(chosen.courier().alive);
    EXPECT_TRUE(chosen.encounterActive());
}

TEST(CourierEncounter, ResetRestartsTheEncounter) {
    GameplayConfig config = courierConfig();
    GameSession session;
    session.initialize(config, 1, 9);
    stepUntilElapsed(session, 0.4f);
    ASSERT_TRUE(session.projectiles().spawn(
        makeShot(session.courier().position, 9999, 1, 0.6f)));
    step(session, 1);
    ASSERT_TRUE(session.courier().resolved);
    EXPECT_GT(session.score(), 0);

    session.reset();
    EXPECT_EQ(session.score(), 0);
    EXPECT_EQ(session.wave(), 9);
    EXPECT_TRUE(session.courier().alive);
    EXPECT_FALSE(session.courier().resolved);
    EXPECT_EQ(session.courier().health, 160);
    EXPECT_TRUE(session.encounterActive());
    EXPECT_EQ(countEvents(session, GameEventType::CourierSpawned), 1);
    EXPECT_EQ(countEvents(session, GameEventType::CourierDestroyed), 0);
}

// --- Path, timing and state machine -----------------------------------------

TEST(CourierEncounter, PathStatesFollowTheAuthoredClock) {
    GameplayConfig config = courierConfig();
    GameSession session;
    session.initialize(config, 1, 9);

    stepUntilElapsed(session, 1.0f);
    EXPECT_EQ(session.courier().state, CourierState::Entering);
    stepUntilElapsed(session, 3.0f);
    EXPECT_EQ(session.courier().state, CourierState::Traverse);
    stepUntilElapsed(session, 8.0f);
    EXPECT_EQ(session.courier().state, CourierState::Return);
    stepUntilElapsed(session, 12.0f);
    EXPECT_EQ(session.courier().state, CourierState::Evade);
    stepUntilElapsed(session, 16.0f);
    EXPECT_EQ(session.courier().state, CourierState::EscapeWarning);
    EXPECT_TRUE(session.courier().warned);
    EXPECT_FALSE(session.courier().resolved);
    EXPECT_TRUE(session.courier().alive);
    EXPECT_TRUE(session.courier().targetable);
}

TEST(CourierEncounter, PathStaysInsideTravelRegionWithoutTeleporting) {
    const GameplayConfig config = courierConfig();
    const glm::vec2 half = config.tuning.playfieldHalfExtents;
    const float minX = -half.x + 0.12f * 2.0f * half.x;
    const float maxX = -half.x + 0.88f * 2.0f * half.x;
    const float maxY = half.y - 0.18f * 2.0f * half.y;
    const float minY = half.y - 0.42f * 2.0f * half.y;
    const float speed = config.courier.travelSpeed * 1.0f;  // upper bound across chapters

    GameSession session;
    session.initialize(config, 1, 9);
    glm::vec2 previous = session.courier().position;
    float traverseOpposite = 0.0f;
    float returnSame = 0.0f;
    int frames = 0;
    while (session.courier().elapsed < 17.5f && frames < 3000) {
        step(session, 1);
        ++frames;
        const Courier& c = session.courier();
        ASSERT_TRUE(c.alive);
        ASSERT_FALSE(c.resolved);
        EXPECT_GE(c.position.x, minX - 0.01f) << "t=" << c.elapsed;
        EXPECT_LE(c.position.x, maxX + 0.01f) << "t=" << c.elapsed;
        if (c.state == CourierState::Traverse || c.state == CourierState::Return ||
            c.state == CourierState::Evade) {
            EXPECT_GE(c.position.y, minY - 0.01f) << "t=" << c.elapsed;
            EXPECT_LE(c.position.y, maxY + 0.01f) << "t=" << c.elapsed;
        }
        const float moved = glm::length(c.position - previous);
        EXPECT_LE(moved, (speed + 0.8f) * kDt) << "t=" << c.elapsed;  // no teleportation
        previous = c.position;
        const float side = static_cast<float>(c.entrySide);
        if (c.state == CourierState::Traverse) {
            traverseOpposite = std::max(traverseOpposite, -c.velocity.x * side);
        } else if (c.state == CourierState::Return) {
            returnSame = std::max(returnSame, c.velocity.x * side);
        }
    }
    ASSERT_GE(session.courier().elapsed, 17.5f);
    // Traverse crosses to the opposite side, Return comes back: authored turns.
    EXPECT_GT(traverseOpposite, 1.0f);
    EXPECT_GT(returnSame, 1.0f);
}

// --- Defensive fire ---------------------------------------------------------

TEST(CourierEncounter, FiresAimedShotAtCapturedPosition) {
    const GameplayConfig config = courierConfig();
    GameSession session;
    session.initialize(config, 1, 9);

    // Advance to the first muzzle charge (initial fire delay 2.0 s).
    int frames = 0;
    while (session.courier().aimTelegraph <= 0.0f && frames < 600) {
        step(session, 1);
        ++frames;
    }
    ASSERT_GT(session.courier().aimTelegraph, 0.0f);
    EXPECT_GE(session.courier().elapsed, 1.95f);
    EXPECT_LE(session.courier().elapsed, 2.10f);
    EXPECT_EQ(session.courier().state, CourierState::Traverse);
    EXPECT_EQ(session.courier().aimTargetPlayer, 0);
    EXPECT_EQ(session.courier().lastTargetPlayer, 0);
    const glm::vec2 captured = session.courier().aimTarget;
    const glm::vec2 playerAtCapture = session.player(0).position();
    EXPECT_FLOAT_EQ(captured.x, playerAtCapture.x);
    EXPECT_FLOAT_EQ(captured.y, playerAtCapture.y);
    EXPECT_EQ(countCourierShotEvents(session), 0);

    // Move the player while the muzzle charges: the shot must still fly to the
    // captured position, not track the ship.
    Inputs moveRight{};
    moveRight[0].move = {1.0f, 0.0f};
    int guard = 0;
    while (findAliveCourierShot(session) == nullptr && guard < 120) {
        step(session, 1, moveRight);
        ++guard;
    }
    const EnemyShot* shot = findAliveCourierShot(session);
    ASSERT_NE(shot, nullptr);
    EXPECT_EQ(shot->damage, 10);
    EXPECT_FLOAT_EQ(shot->radius, 0.24f);
    EXPECT_FLOAT_EQ(shot->lifetime, 6.0f);
    EXPECT_NEAR(glm::length(shot->velocity), 5.5f, 1e-3f);
    const glm::vec2 expected = glm::normalize(captured - shot->position);
    const glm::vec2 actual = glm::normalize(shot->velocity);
    EXPECT_GT(glm::dot(expected, actual), 0.999f);
    EXPECT_GT(glm::length(session.player(0).position() - captured), 0.3f)
        << "player must have moved after capture";

    EXPECT_EQ(countCourierShotEvents(session), 1);
    const GameEvent* fired = findEvent(session, GameEventType::EnemyShot);
    ASSERT_NE(fired, nullptr);
    EXPECT_EQ(fired->archetype, static_cast<int>(kCourierShotArchetype));
    EXPECT_EQ(fired->playerIndex, 0);
    EXPECT_FLOAT_EQ(session.courier().aimTelegraph, 0.0f);
    EXPECT_GT(session.courier().fireCooldown, 0.0f);
}

TEST(CourierEncounter, CooperativeTargetsAlternate) {
    GameplayConfig config = courierConfig();
    config.courier.initialFireDelay = 1.0f;
    config.courier.aimTelegraph = 0.30f;
    config.courier.chapters[0].shotInterval = 1.0f;
    GameSession session;
    session.initialize(config, 2, 9);

    std::vector<int> targets;
    std::vector<glm::vec2> captured;
    float previousTelegraph = 0.0f;
    for (int frame = 0; frame < 300 && targets.size() < 4; ++frame) {
        step(session, 1);
        const Courier& c = session.courier();
        if (previousTelegraph <= 0.0f && c.aimTelegraph > 0.0f) {
            targets.push_back(c.aimTargetPlayer);
            captured.push_back(c.aimTarget);
        }
        previousTelegraph = c.aimTelegraph;
    }
    ASSERT_EQ(targets.size(), 4u);
    EXPECT_EQ(targets[0], 0);
    EXPECT_EQ(targets[1], 1);
    EXPECT_EQ(targets[2], 0);
    EXPECT_EQ(targets[3], 1);
    for (std::size_t i = 0; i < targets.size(); ++i) {
        const Player& ship = session.player(targets[i]);
        EXPECT_TRUE(ship.isAlive());
        EXPECT_FLOAT_EQ(captured[i].x, ship.position().x);
        EXPECT_FLOAT_EQ(captured[i].y, ship.position().y);
    }
    EXPECT_GE(countCourierShotEvents(session), 3);
}

TEST(CourierEncounter, CooperativeSkipsDefeatedPlayer) {
    GameplayConfig config = courierConfig();
    config.courier.initialFireDelay = 1.0f;
    config.courier.aimTelegraph = 0.30f;
    config.courier.chapters[0].shotInterval = 0.5f;
    GameSession session;
    session.initialize(config, 2, 9);

    // First charge targets player 0.
    int frames = 0;
    while (session.courier().aimTelegraph <= 0.0f && frames < 300) {
        step(session, 1);
        ++frames;
    }
    ASSERT_EQ(session.courier().aimTargetPlayer, 0);
    // Player 0 is destroyed and enters respawn: the next charge must pick player 1.
    session.damagePlayer(0, 100000);
    ASSERT_FALSE(session.player(0).isAlive());
    bool sawRetarget = false;
    for (int frame = 0; frame < 120 && !sawRetarget; ++frame) {
        const float before = session.courier().aimTelegraph;
        step(session, 1);
        const Courier& c = session.courier();
        if (before <= 0.0f && c.aimTelegraph > 0.0f) {
            EXPECT_EQ(c.aimTargetPlayer, 1);
            sawRetarget = true;
        }
    }
    EXPECT_TRUE(sawRetarget);
}

TEST(CourierEncounter, DoesNotFireDuringEntryOrDeparture) {
    GameplayConfig config = courierConfig();
    config.courier.initialFireDelay = 0.5f;  // would be ready during entry
    config.courier.aimTelegraph = 0.30f;
    config.courier.escapeDeadline = 6.0f;
    config.courier.escapeWarning = 1.0f;
    config.courier.chapters[0].shotInterval = 0.4f;
    GameSession session;
    session.initialize(config, 1, 9);

    // Entry (0 - 1.5 s): the cooldown expires at 0.5 s but entry blocks firing.
    stepUntilElapsed(session, 1.4f);
    EXPECT_EQ(session.courier().state, CourierState::Entering);
    EXPECT_FLOAT_EQ(session.courier().aimTelegraph, 0.0f);
    EXPECT_EQ(countCourierShotEvents(session), 0);
    EXPECT_EQ(countAliveCourierShots(session), 0);

    // Traverse begins at 1.5 s: the pending attack starts immediately.
    stepUntilElapsed(session, 1.55f);
    EXPECT_EQ(session.courier().state, CourierState::Traverse);
    EXPECT_GT(session.courier().aimTelegraph, 0.0f);

    // Final departure: a muzzle charge in progress at the deadline is cancelled
    // and no shot is fired while the courier climbs out.
    int frames = 0;
    float telegraphBefore = 0.0f;
    int shotsBeforeDeparture = 0;
    while (session.courier().state != CourierState::Escaping && frames < 900) {
        telegraphBefore = session.courier().aimTelegraph;
        shotsBeforeDeparture = countCourierShotEvents(session);
        step(session, 1);
        ++frames;
    }
    ASSERT_EQ(session.courier().state, CourierState::Escaping);
    EXPECT_GT(telegraphBefore, 0.0f) << "a charge should be in progress at the deadline";
    EXPECT_FLOAT_EQ(session.courier().aimTelegraph, 0.0f);
    EXPECT_EQ(countCourierShotEvents(session), shotsBeforeDeparture);
    const int shotsAtDeparture = countCourierShotEvents(session);
    while (session.courier().alive && frames < 1200) {
        const float before = session.courier().aimTelegraph;
        step(session, 1);
        ++frames;
        if (session.courier().state == CourierState::Escaping) {
            EXPECT_FLOAT_EQ(session.courier().aimTelegraph, 0.0f);
        }
        EXPECT_FALSE(before <= 0.0f && session.courier().aimTelegraph > 0.0f);
    }
    EXPECT_FALSE(session.courier().alive);
    EXPECT_EQ(countCourierShotEvents(session), shotsAtDeparture);
}

// --- Escape, deadline arbitration and rewards --------------------------------

TEST(CourierEncounter, EscapesAtDeadlineWithoutScoreOrRewards) {
    const GameplayConfig config = courierConfig();
    GameSession session;
    session.initialize(config, 1, 9);

    stepUntilElapsed(session, 14.9f);
    EXPECT_EQ(countEvents(session, GameEventType::CourierEscapeWarning), 0);
    EXPECT_FALSE(session.courier().warned);
    EXPECT_TRUE(session.encounterActive());

    stepUntilElapsed(session, 15.05f);
    EXPECT_EQ(session.courier().state, CourierState::EscapeWarning);
    EXPECT_TRUE(session.courier().warned);
    ASSERT_EQ(countEvents(session, GameEventType::CourierEscapeWarning), 1);
    const GameEvent* warning = findEvent(session, GameEventType::CourierEscapeWarning);
    ASSERT_NE(warning, nullptr);
    EXPECT_GE(warning->value, 2900);
    EXPECT_LE(warning->value, 3000);
    EXPECT_EQ(warning->archetype, kCourierDefinitionId);

    // Step to the deadline frame: escape commits exactly once.
    int frames = 0;
    while (session.courier().elapsed + kDt < 18.0f && frames < 600) {
        step(session, 1);
        ++frames;
    }
    EXPECT_FALSE(session.courier().resolved);
    step(session, 1);
    const Courier& c = session.courier();
    EXPECT_TRUE(c.resolved);
    EXPECT_FALSE(c.destroyed);
    EXPECT_EQ(c.state, CourierState::Escaping);
    EXPECT_FALSE(c.targetable);
    EXPECT_FALSE(session.encounterActive());
    EXPECT_EQ(countEvents(session, GameEventType::CourierEscaped), 1);
    EXPECT_EQ(countEvents(session, GameEventType::CourierDestroyed), 0);
    EXPECT_EQ(findEvent(session, GameEventType::CourierEscaped)->value, 0);
    EXPECT_EQ(session.score(), 0);
    EXPECT_EQ(countAlivePickups(session), 0);
    EXPECT_EQ(session.courier().health, 160);

    // Departure presentation: stays alive while climbing out, capped by exitDuration.
    EXPECT_TRUE(c.alive);
    step(session, 30);
    EXPECT_TRUE(session.courier().alive);
    EXPECT_EQ(session.courier().state, CourierState::Escaping);
    step(session, 90);
    EXPECT_FALSE(session.courier().alive);
    EXPECT_EQ(session.courier().state, CourierState::Resolved);
    EXPECT_EQ(countEvents(session, GameEventType::CourierEscaped), 1);
    EXPECT_EQ(countEvents(session, GameEventType::CourierDestroyed), 0);

    // The wave completes once the encounter has resolved.
    EXPECT_EQ(session.waveState(), WaveState::Intermission);
    EXPECT_EQ(countEvents(session, GameEventType::WaveCompleted), 1);
}

TEST(CourierEncounter, DestructionWinsAtTheDeadline) {
    const GameplayConfig config = courierConfig();

    // Control: without damage the same frame commits escape.
    {
        GameSession control;
        control.initialize(config, 1, 9);
        int frames = 0;
        while (control.courier().elapsed + kDt < 18.0f && frames < 1200) {
            step(control, 1);
            ++frames;
        }
        step(control, 1);
        EXPECT_TRUE(control.courier().resolved);
        EXPECT_FALSE(control.courier().destroyed);
        EXPECT_EQ(countEvents(control, GameEventType::CourierEscaped), 1);
        EXPECT_EQ(countEvents(control, GameEventType::CourierDestroyed), 0);
    }

    // Damage accepted in the deadline step wins over escape.
    GameSession session;
    session.initialize(config, 1, 9);
    int frames = 0;
    while (session.courier().elapsed + kDt < 18.0f && frames < 1200) {
        step(session, 1);
        ++frames;
    }
    ASSERT_FALSE(session.courier().resolved);
    ASSERT_TRUE(session.courier().targetable);
    ASSERT_TRUE(session.projectiles().spawn(
        makeShot(session.courier().position, 9999, 1, 0.6f)));
    step(session, 1);
    const Courier& c = session.courier();
    EXPECT_GE(c.elapsed, 18.0f);
    EXPECT_TRUE(c.resolved);
    EXPECT_TRUE(c.destroyed);
    EXPECT_FALSE(c.alive);
    EXPECT_EQ(c.state, CourierState::Resolved);
    EXPECT_EQ(countEvents(session, GameEventType::CourierDestroyed), 1);
    EXPECT_EQ(countEvents(session, GameEventType::CourierEscaped), 0);
    EXPECT_EQ(session.score(), 750);
    EXPECT_EQ(countAlivePickups(session, PickupType::WeaponBeacon), 1);
    EXPECT_EQ(countAlivePickups(session, PickupType::StarCore), 0);
}

TEST(CourierEncounter, DestructionAwardsScoreAndReleasesSharedRewards) {
    GameplayConfig config = courierConfig();
    config.pickups.maxDropsPerWave = 0;  // rewards never touch the random-drop budget
    config.pickups.fallSpeed = 0.0f;
    config.pickups.lifetime = 100.0f;
    GameSession session;
    session.initialize(config, 1, 9);

    stepUntilElapsed(session, 0.4f);
    ASSERT_TRUE(session.courier().targetable);
    const glm::vec2 courierPosition = session.courier().position;
    ASSERT_TRUE(session.projectiles().spawn(makeShot(courierPosition, 9999, 1, 0.4f)));
    step(session, 1);

    const Courier& c = session.courier();
    EXPECT_TRUE(c.resolved);
    EXPECT_TRUE(c.destroyed);
    EXPECT_FALSE(c.alive);
    EXPECT_FALSE(c.targetable);
    EXPECT_EQ(c.state, CourierState::Resolved);
    EXPECT_EQ(c.health, 0);
    EXPECT_TRUE(c.rewardReleased);
    EXPECT_FALSE(session.encounterActive());

    // Score and contribution.
    EXPECT_EQ(session.score(), 750);
    EXPECT_EQ(session.player(0).scoreContribution(), 750);
    EXPECT_EQ(session.player(0).damageDealt(), 9999);
    ASSERT_EQ(countEvents(session, GameEventType::CourierDestroyed), 1);
    const GameEvent* destroyed = findEvent(session, GameEventType::CourierDestroyed);
    ASSERT_NE(destroyed, nullptr);
    EXPECT_EQ(destroyed->value, 750);
    EXPECT_EQ(destroyed->playerIndex, 0);
    EXPECT_EQ(destroyed->archetype, kCourierDefinitionId);
    ASSERT_EQ(countEvents(session, GameEventType::EnemyHit), 1);
    EXPECT_EQ(findEvent(session, GameEventType::EnemyHit)->archetype, kCourierDefinitionId);
    EXPECT_EQ(findEvent(session, GameEventType::EnemyHit)->value, 9999);

    // Immediate shared Weapon Beacon; the shared Star Core follows 0.65 s later.
    ASSERT_EQ(countAlivePickups(session, PickupType::WeaponBeacon), 1);
    EXPECT_EQ(countAlivePickups(session, PickupType::StarCore), 0);
    const Pickup beacon = alivePickups(session, PickupType::WeaponBeacon)[0];
    EXPECT_EQ(beacon.owner, -1);
    EXPECT_FALSE(beacon.fromCharity);
    EXPECT_NEAR(beacon.position.x, courierPosition.x, 0.2f);
    EXPECT_NEAR(beacon.position.y, courierPosition.y, 0.2f);
    EXPECT_LT(static_cast<int>(beacon.weapon), kWeaponCount);
    EXPECT_FLOAT_EQ(beacon.swayAmplitude, config.pickups.swayAmplitude * 0.6f);

    step(session, 20);  // 0.333 s: core not yet released
    EXPECT_EQ(countAlivePickups(session, PickupType::StarCore), 0);
    step(session, 21);  // ~0.68 s: core released
    ASSERT_EQ(countAlivePickups(session, PickupType::StarCore), 1);
    const Pickup core = alivePickups(session, PickupType::StarCore)[0];
    EXPECT_EQ(core.owner, -1);
    EXPECT_FALSE(core.fromCharity);
    EXPECT_NEAR(core.position.x, courierPosition.x, 0.2f);
    EXPECT_NEAR(core.position.y, courierPosition.y, 0.2f);
    EXPECT_EQ(countAlivePickups(session), 2);
    EXPECT_EQ(session.pickups().activeCount(), 2u);

    // Escorts are none in chapter 1 and the wave clears once resolved.
    EXPECT_EQ(session.waveState(), WaveState::Intermission);
    EXPECT_EQ(countEvents(session, GameEventType::WaveCompleted), 1);
    // Rewards stay collectable during the intermission (existing expiry rules).
    step(session, 120);
    EXPECT_EQ(countAlivePickups(session), 2);
}

TEST(CourierEncounter, EntryPulseBlocksDamageUntilTargetable) {
    GameplayConfig config = courierConfig();
    GameSession session;
    session.initialize(config, 1, 9);
    Projectile shot = makeShot(session.courier().position, 50, 1, 0.6f);
    shot.lifetime = 0.2f;  // expires before the courier becomes targetable
    ASSERT_TRUE(session.projectiles().spawn(shot));
    step(session, 1);
    EXPECT_FALSE(session.courier().targetable);
    EXPECT_EQ(session.courier().health, 160);
    EXPECT_EQ(countEvents(session, GameEventType::EnemyHit), 0);
    step(session, 40);
    EXPECT_TRUE(session.courier().targetable);
    EXPECT_EQ(session.courier().health, 160);
    EXPECT_FALSE(session.courier().resolved);
}

TEST(CourierEncounter, PierceSplashAndChainIncludeCourier) {
    const GameplayConfig config = courierConfig();

    // Pierce: the shot damages the courier once and continues past it.
    {
        GameSession session;
        session.initialize(config, 1, 9);
        stepUntilElapsed(session, 0.4f);
        Projectile shot = makeShot(session.courier().position, 30, 2, 0.4f);
        shot.velocity = {0.0f, 1.0f};
        ASSERT_TRUE(session.projectiles().spawn(shot));
        step(session, 1);
        EXPECT_EQ(session.courier().health, 130);
        EXPECT_EQ(session.courier().maxHealth, 160);
        ASSERT_EQ(countEvents(session, GameEventType::EnemyHit), 1);
        const Projectile& live = session.projectiles().projectiles()[0];
        EXPECT_TRUE(live.alive);
        EXPECT_EQ(live.pierce, 1);
        EXPECT_TRUE(live.courierHit);
        // Same shot never hits the courier twice.
        const glm::vec2 cpos = session.courier().position;
        session.projectiles().projectiles()[0].position = cpos;
        step(session, 1);
        EXPECT_EQ(session.courier().health, 130);
        EXPECT_EQ(countEvents(session, GameEventType::EnemyHit), 1);
    }

    // Direct splash hit on the courier itself: splash never double-hits the
    // target that was struck directly, but the burst event still fires.
    {
        GameSession session;
        session.initialize(config, 1, 9);
        stepUntilElapsed(session, 0.4f);
        Projectile shot = makeShot(session.courier().position, 20, 1, 0.4f);
        shot.splashRadius = 2.0f;
        shot.splashDamageScale = 0.5f;
        ASSERT_TRUE(session.projectiles().spawn(shot));
        step(session, 1);
        EXPECT_EQ(session.courier().health, 140);  // 20 direct only
        EXPECT_EQ(countEvents(session, GameEventType::ProjectileBurst), 1);
        EXPECT_EQ(countEvents(session, GameEventType::EnemyHit), 1);
        EXPECT_FALSE(session.projectiles().projectiles()[0].alive);
    }

    // Splash from a neighbouring target reaches the courier with the scaled
    // damage. A stationary escort rides on the courier to act as the target.
    {
        GameSession session;
        session.initialize(config, 1, 9);
        stepUntilElapsed(session, 0.4f);
        Enemy escort;
        escort.archetype = EnemyArchetype::Drone;
        escort.position = session.courier().position;
        escort.radius = 0.5f;
        escort.maxHealth = 1000;
        escort.health = 1000;
        escort.scoreValue = 0;
        escort.formationSlot = -1;
        escort.slot = 0;
        escort.escort = true;
        escort.escortOffset = {0.0f, 0.0f};
        escort.fireInterval = 999.0f;
        escort.fireCooldown = 999.0f;
        escort.alive = true;
        ASSERT_GE(session.enemies().spawn(escort), 0);
        step(session, 1);
        Projectile shot = makeShot(session.courier().position, 20, 1, 0.4f);
        shot.splashRadius = 3.0f;
        shot.splashDamageScale = 0.5f;
        ASSERT_TRUE(session.projectiles().spawn(shot));
        step(session, 1);
        EXPECT_EQ(session.courier().health, 150);  // 10 splash
        EXPECT_EQ(countEvents(session, GameEventType::ProjectileBurst), 1);
        ASSERT_EQ(countEvents(session, GameEventType::EnemyHit), 2);
    }

    // Chain: a shot that strikes an escort chains to the nearby courier.
    {
        GameSession session;
        session.initialize(config, 1, 9);
        stepUntilElapsed(session, 0.4f);
        Enemy escort;
        escort.archetype = EnemyArchetype::Drone;
        escort.position = session.courier().position;
        escort.radius = 0.5f;
        escort.maxHealth = 1000;
        escort.health = 1000;
        escort.scoreValue = 0;
        escort.formationSlot = -1;
        escort.slot = 0;
        escort.escort = true;
        escort.escortOffset = {0.0f, 0.0f};
        escort.fireInterval = 999.0f;
        escort.fireCooldown = 999.0f;
        escort.alive = true;
        ASSERT_GE(session.enemies().spawn(escort), 0);
        step(session, 1);
        Projectile shot = makeShot(session.courier().position, 20, 1, 0.4f);
        shot.chainCount = 2;
        shot.chainRange = 4.0f;
        shot.chainDamageScale = 0.5f;
        ASSERT_TRUE(session.projectiles().spawn(shot));
        step(session, 1);
        EXPECT_EQ(session.courier().health, 150);  // 10 chained once
        int courierHits = 0;
        for (const GameEvent& event : session.events()) {
            if (event.type == GameEventType::EnemyHit &&
                event.archetype == kCourierDefinitionId) {
                ++courierHits;
            }
        }
        EXPECT_EQ(courierHits, 1);
    }
}

// --- Escorts ------------------------------------------------------------------

TEST(CourierEncounter, EscortsGuardWithdrawWithoutScoreOrDrops) {
    GameplayConfig config = courierConfig();
    config.pickups.dropChance = 1.0f;
    config.pickups.maxDropsPerWave = 99;
    config.pickups.fallSpeed = 0.0f;
    config.pickups.lifetime = 100.0f;
    config.rules.initialInvulnerability = 5.0f;  // keep the ship out of contact tests
    GameSession session;
    session.initialize(config, 1, 29);  // chapter 3: 1 drone escort

    EXPECT_EQ(session.encounterChapter(), 3);
    ASSERT_EQ(session.encounterKind(), EncounterKind::Courier);
    stepUntilElapsed(session, 0.4f);
    EXPECT_EQ(session.enemiesRemaining(), 0u);
    stepUntilElapsed(session, 0.7f);
    EXPECT_TRUE(session.courier().escortsSpawned);
    ASSERT_EQ(session.enemiesRemaining(), 1u);
    const Enemy* escort = findAliveEscort(session);
    ASSERT_NE(escort, nullptr);
    EXPECT_EQ(escort->archetype, EnemyArchetype::Drone);
    EXPECT_EQ(escort->formationSlot, -1);
    // Guarding: holds the flanking offset near the courier while it crosses.
    const glm::vec2 offset = escort->position - session.courier().position;
    EXPECT_LT(glm::length(offset), 3.0f);

    // Let the courier fire at least once, then destroy it.
    stepUntilElapsed(session, 2.6f);
    ASSERT_GE(countAliveCourierShots(session), 1);
    ASSERT_TRUE(session.projectiles().spawn(
        makeShot(session.courier().position, 9999, 1, 0.6f)));
    step(session, 1);
    ASSERT_TRUE(session.courier().destroyed);
    EXPECT_EQ(session.enemiesRemaining(), 0u);       // escorts withdraw
    EXPECT_EQ(countEvents(session, GameEventType::EnemyDestroyed), 0);  // no score/event
    EXPECT_EQ(session.score(), 1000);                // courier score only
    EXPECT_EQ(countAliveEnemyShots(session), 0);     // courier + escort bolts retired
    EXPECT_EQ(countEvents(session, GameEventType::CourierDestroyed), 1);

    // No random drops: only the two explicit courier rewards.
    step(session, 45);  // > 0.65 s: core released
    ASSERT_EQ(countAlivePickups(session), 2);
    EXPECT_EQ(countAlivePickups(session, PickupType::WeaponBeacon), 1);
    EXPECT_EQ(countAlivePickups(session, PickupType::StarCore), 1);
}

TEST(CourierEncounter, EscortKilledGrantsScoreButNeverDropsPickup) {
    GameplayConfig config = courierConfig();
    config.pickups.dropChance = 1.0f;
    config.pickups.maxDropsPerWave = 99;
    config.pickups.fallSpeed = 0.0f;
    config.pickups.lifetime = 100.0f;
    config.rules.initialInvulnerability = 5.0f;
    GameSession session;
    session.initialize(config, 1, 29);
    stepUntilElapsed(session, 0.8f);
    const Enemy* escort = findAliveEscort(session);
    ASSERT_NE(escort, nullptr);
    const glm::vec2 escortPosition = escort->position;
    const int escortScore = escort->scoreValue;
    ASSERT_GT(escortScore, 0);
    ASSERT_TRUE(session.projectiles().spawn(
        makeShot(escortPosition, 99999, 1, 0.4f)));
    step(session, 1);
    EXPECT_EQ(session.enemiesRemaining(), 0u);
    ASSERT_EQ(countEvents(session, GameEventType::EnemyDestroyed), 1);
    const GameEvent* destroyed = findEvent(session, GameEventType::EnemyDestroyed);
    EXPECT_EQ(destroyed->archetype, static_cast<int>(EnemyArchetype::Drone));
    EXPECT_EQ(destroyed->value, escortScore);
    EXPECT_EQ(session.score(), escortScore);
    EXPECT_EQ(countAlivePickups(session), 0);  // escorts never roll random drops
    EXPECT_TRUE(session.courier().alive);
    EXPECT_FALSE(session.courier().resolved);
    EXPECT_EQ(session.courier().health, 210);
    // Escorts are not replaced.
    step(session, 90);
    EXPECT_EQ(session.enemiesRemaining(), 0u);
}

TEST(CourierEncounter, ChapterFourSpawnsTwoEscorts) {
    GameplayConfig config = courierConfig();
    config.rules.initialInvulnerability = 5.0f;
    GameSession session;
    session.initialize(config, 1, 39);  // chapter 4: 2 drones
    EXPECT_EQ(session.encounterChapter(), 4);
    EXPECT_EQ(session.courier().health, 245);
    stepUntilElapsed(session, 0.8f);
    EXPECT_EQ(session.enemiesRemaining(), 2u);
    int escorts = 0;
    for (const Enemy& enemy : session.enemies().enemies()) {
        if (enemy.alive) {
            EXPECT_TRUE(enemy.escort);
            EXPECT_EQ(enemy.archetype, EnemyArchetype::Drone);
            EXPECT_EQ(enemy.formationSlot, -1);
            ++escorts;
        }
    }
    EXPECT_EQ(escorts, 2);
}

TEST(CourierEncounter, ContactDamagesPlayerOncePerPass) {
    const GameplayConfig base = courierConfig();
    // Discover the seeded entry side, then place the ship on the entry path.
    GameSession probe;
    probe.initialize(base, 1, 9);
    const int side = probe.courier().entrySide;
    ASSERT_TRUE(side == -1 || side == 1);

    GameplayConfig config = courierConfig();
    config.tuning.spawnP1 = {side < 0 ? -12.16f : 12.16f, 8.2f};
    GameSession session;
    session.initialize(config, 1, 9);
    ASSERT_EQ(session.courier().entrySide, side);
    const int healthBefore = session.player(0).health();
    const int shieldBefore = session.player(0).shield();

    step(session, 120);  // 2 s: the courier passes through the ship once
    ASSERT_EQ(countEvents(session, GameEventType::PlayerHit), 1);
    const GameEvent* hit = findEvent(session, GameEventType::PlayerHit);
    EXPECT_EQ(hit->value, config.tuning.enemyCollisionDamage);
    EXPECT_EQ(hit->playerIndex, 0);
    const int lost = (healthBefore + shieldBefore) -
                     (session.player(0).health() + session.player(0).shield());
    EXPECT_EQ(lost, config.tuning.enemyCollisionDamage);
    EXPECT_EQ(session.courier().health, 160);  // the courier is unharmed
    EXPECT_TRUE(session.courier().alive);
    EXPECT_FALSE(session.courier().resolved);
    EXPECT_EQ(session.score(), 0);
    EXPECT_EQ(countEvents(session, GameEventType::CourierDestroyed), 0);
    EXPECT_EQ(countEvents(session, GameEventType::CourierEscaped), 0);
}

// --- Drift Cache (Supply Run) -------------------------------------------------

TEST(SupplyRun, DeliversOnScheduleAndResolvesAtDuration) {
    GameplayConfig config = courierConfig();
    config.pickups.fallSpeed = 0.0f;
    config.pickups.lifetime = 100.0f;
    config.tuning.spawnP1 = {-9.0f, -6.0f};  // away from every delivery lane
    config.wave.formations.clear();
    FormationSpec spec;
    spec.time = 0.05f;
    spec.archetype = EnemyArchetype::Drone;
    spec.shape = FormationShape::Line;
    spec.count = 1;
    spec.origin = {0.0f, 8.0f};
    config.wave.formations.push_back(spec);  // ignored by the Drift Cache
    GameSession session;
    session.initialize(config, 1, 49);
    ASSERT_EQ(session.encounterKind(), EncounterKind::SupplyRun);

    // Ordinary formations are skipped and the wave enters Clearing immediately.
    step(session, 1);
    EXPECT_EQ(session.waveState(), WaveState::Clearing);
    EXPECT_EQ(session.enemiesRemaining(), 0u);
    EXPECT_EQ(session.pendingFormations(), 0);
    step(session, 60);
    EXPECT_EQ(session.enemiesRemaining(), 0u);
    EXPECT_EQ(countEvents(session, GameEventType::CourierSpawned), 0);
    EXPECT_EQ(countEvents(session, GameEventType::CourierDestroyed), 0);
    EXPECT_EQ(countAlivePickups(session), 0);

    // 1.5 s: first Star Core, left lane (-4.5, half.y * 0.55), shared.
    while (session.supplyRunTime() < 1.55f) step(session, 1);
    ASSERT_EQ(countAlivePickups(session), 1);
    {
        const Pickup first = alivePickups(session, PickupType::StarCore)[0];
        EXPECT_NEAR(first.position.x, -4.5f, 0.6f);
        EXPECT_NEAR(first.position.y, config.tuning.playfieldHalfExtents.y * 0.55f, 0.05f);
        EXPECT_EQ(first.owner, -1);
        EXPECT_FALSE(first.fromCharity);
    }
    step(session, 120);  // ~3.55 s: nothing else yet
    EXPECT_LT(session.supplyRunTime(), 5.5f);
    EXPECT_EQ(countAlivePickups(session), 1);

    // 5.5 s: Weapon Beacon on the right lane (+4.5).
    while (session.supplyRunTime() < 5.55f) step(session, 1);
    ASSERT_EQ(countAlivePickups(session), 2);
    ASSERT_EQ(countAlivePickups(session, PickupType::WeaponBeacon), 1);
    {
        const Pickup beacon = alivePickups(session, PickupType::WeaponBeacon)[0];
        EXPECT_NEAR(beacon.position.x, 4.5f, 0.6f);
        EXPECT_NEAR(beacon.position.y, config.tuning.playfieldHalfExtents.y * 0.55f, 0.05f);
        EXPECT_EQ(beacon.owner, -1);
        EXPECT_LT(static_cast<int>(beacon.weapon), kWeaponCount);
    }

    // 9.5 s: second Star Core on the centre lane (0.0).
    while (session.supplyRunTime() < 9.55f) step(session, 1);
    ASSERT_EQ(countAlivePickups(session, PickupType::StarCore), 2);
    EXPECT_EQ(countAlivePickups(session, PickupType::WeaponBeacon), 1);
    EXPECT_EQ(countAlivePickups(session), 3);
    {
        std::vector<Pickup> cores = alivePickups(session, PickupType::StarCore);
        std::sort(cores.begin(), cores.end(),
                  [](const Pickup& a, const Pickup& b) { return a.position.x < b.position.x; });
        EXPECT_NEAR(cores[0].position.x, -4.5f, 0.6f);
        EXPECT_NEAR(cores[1].position.x, 0.0f, 0.6f);
    }
    EXPECT_TRUE(session.encounterActive());
    EXPECT_GT(session.supplyRunRemaining(), 0.0f);
    EXPECT_EQ(countEvents(session, GameEventType::CourierDestroyed), 0);
    EXPECT_EQ(session.score(), 0);

    // 14.0 s: the supply interval completes and the wave clears.
    step(session, 40);
    EXPECT_GT(session.supplyRunTime(), 10.0f);
    EXPECT_TRUE(session.encounterActive());
    while (session.encounterActive()) step(session, 1);
    EXPECT_NEAR(session.supplyRunTime(), 14.0f, 0.05f);
    EXPECT_FLOAT_EQ(session.supplyRunRemaining(), 0.0f);
    EXPECT_EQ(countAlivePickups(session), 3);
    step(session, 1);
    EXPECT_EQ(session.waveState(), WaveState::Intermission);
    EXPECT_EQ(countEvents(session, GameEventType::WaveCompleted), 1);
    EXPECT_EQ(countEvents(session, GameEventType::CourierSpawned), 0);
    EXPECT_EQ(countEvents(session, GameEventType::CourierDestroyed), 0);
    EXPECT_EQ(countEvents(session, GameEventType::CourierEscaped), 0);
}

TEST(SupplyRun, CooperativeRunAddsAnExtraSharedStarCore) {
    GameplayConfig config = courierConfig();
    config.pickups.fallSpeed = 0.0f;
    config.pickups.lifetime = 100.0f;
    config.tuning.spawnP1 = {-9.0f, -6.0f};
    config.tuning.spawnP2 = {9.0f, -6.0f};
    GameSession session;
    session.initialize(config, 2, 49);
    ASSERT_EQ(session.encounterKind(), EncounterKind::SupplyRun);

    while (session.supplyRunTime() < 7.6f) step(session, 1);
    // 1.5 s core, 5.5 s beacon and the 7.5 s co-op extra core.
    ASSERT_EQ(countAlivePickups(session, PickupType::StarCore), 2);
    EXPECT_EQ(countAlivePickups(session, PickupType::WeaponBeacon), 1);
    {
        std::vector<Pickup> cores = alivePickups(session, PickupType::StarCore);
        std::sort(cores.begin(), cores.end(),
                  [](const Pickup& a, const Pickup& b) { return a.position.x < b.position.x; });
        EXPECT_NEAR(cores[0].position.x, -4.5f, 0.6f);
        EXPECT_NEAR(cores[1].position.x, 2.2f, 0.6f);  // extra lane index 3
        EXPECT_EQ(cores[1].owner, -1);                 // shared, not per-player
    }

    while (session.supplyRunTime() < 9.6f) step(session, 1);
    EXPECT_EQ(countAlivePickups(session, PickupType::StarCore), 3);
    EXPECT_EQ(countAlivePickups(session, PickupType::WeaponBeacon), 1);
    EXPECT_EQ(countAlivePickups(session), 4);
}

TEST(SupplyRun, LimitsHazardsToSmallRocksAndCapsThem) {
    GameplayConfig config = courierConfig();
    config.hazards.enabled = true;
    config.hazards.profiles = {
        makeProfile("drift_test", 20.0f, 2.0f, 2.0f, 1.0f, 0.0f, 0.0f, HazardMovement::Drift)};
    GameSession session;
    session.initialize(config, 1, 49);
    ASSERT_EQ(session.encounterKind(), EncounterKind::SupplyRun);
    // Chapter 5 selects shatterveil_mix from the catalogue; with a single
    // profile the chapter index wraps onto the test profile.
    EXPECT_EQ(session.hazardProfile().id, "drift_test");

    step(session, 300);  // 5 s
    EXPECT_GT(session.hazards().activeCount(), 0u);
    EXPECT_EQ(session.hazards().activeCount(), 10u);  // capped at maxHazards
    for (const Hazard& hazard : session.hazards().hazards()) {
        if (hazard.alive) {
            EXPECT_EQ(hazard.size, HazardSize::Small);  // Big rolls downgraded
        }
    }
    step(session, 240);  // 9 s: still capped
    EXPECT_LE(session.hazards().activeCount(), 10u);
}

TEST(SupplyRun, SuppressesRandomDropsFromDefeatedEnemies) {
    // Baseline: outside a supply run the same kill rolls a drop with dropChance 1.
    auto runKill = [](bool allowRandomDrops) {
        GameplayConfig config = courierConfig();
        config.pickups.dropChance = 1.0f;
        config.pickups.maxDropsPerWave = 99;
        config.pickups.fallSpeed = 0.0f;
        config.pickups.lifetime = 100.0f;
        config.tuning.spawnP1 = {-9.0f, -6.0f};
        config.supplyRun.allowRandomDrops = allowRandomDrops;
        GameSession session;
        session.initialize(config, 1, 49);
        step(session, 180);  // 3 s: first delivery (1.5 s) is on the field
        Enemy enemy;
        enemy.archetype = EnemyArchetype::Drone;
        enemy.position = {0.0f, 0.0f};
        enemy.radius = 0.5f;
        enemy.maxHealth = 10;
        enemy.health = 10;
        enemy.scoreValue = 0;
        enemy.formationSlot = -1;
        enemy.slot = 0;
        enemy.fireInterval = 999.0f;
        enemy.fireCooldown = 999.0f;
        enemy.alive = true;
        if (session.enemies().spawn(enemy) < 0) {
            return -1;
        }
        step(session, 1);
        const int before = countAlivePickups(session);
        if (!session.projectiles().spawn(makeShot({0.0f, 0.0f}, 9999, 1, 0.4f))) {
            return -1;
        }
        step(session, 1);
        if (session.enemiesRemaining() != 0u ||
            countEvents(session, GameEventType::EnemyDestroyed) != 1) {
            return -1;
        }
        return countAlivePickups(session) - before;
    };
    EXPECT_EQ(runKill(false), 0);  // Drift Cache: random drops disabled
    EXPECT_EQ(runKill(true), 1);   // explicit opt-in still rolls
}
