#include <gtest/gtest.h>

#include "gameplay/GameSession.h"
#include "gameplay/GameplayConfig.h"
#include "gameplay/Hazard.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <string>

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

void step(GameSession& session, int frames) {
    Inputs inputs{};
    for (int i = 0; i < frames; ++i) {
        session.update(kDt, inputs);
    }
}

HazardProfile makeProfile(const char* id, float density, float speedMin, float speedMax, float big,
                          float small, float fragment, float cold, float ember, float solar,
                          HazardMovement movement, float angleMinDeg, float angleMaxDeg) {
    HazardProfile profile;
    profile.id = id;
    profile.density = density;
    profile.speedMin = speedMin;
    profile.speedMax = speedMax;
    profile.mixBig = big;
    profile.mixSmall = small;
    profile.mixFragment = fragment;
    profile.tempCold = cold;
    profile.tempEmber = ember;
    profile.tempSolar = solar;
    profile.movement = movement;
    profile.angleMinDeg = angleMinDeg;
    profile.angleMaxDeg = angleMaxDeg;
    return profile;
}

/// Hazards enabled, no random drops, no invulnerability and a formation that
/// never spawns so the wave stays in Spawning while the hazard director runs.
GameplayConfig hazardConfig() {
    GameplayConfig config = GameplayConfig::defaults();
    config.rules.initialInvulnerability = 0.0f;
    config.rules.respawnInvulnerability = 0.0f;
    config.wave.clearDelay = 100.0f;
    config.wave.clearBonus = 0;
    config.pickups.dropChance = 0.0f;
    config.hazards.enabled = true;
    FormationSpec spec;
    spec.time = 1000.0f;
    spec.archetype = EnemyArchetype::Drone;
    spec.shape = FormationShape::Line;
    spec.count = 1;
    spec.origin = {0.0f, 10.5f};
    config.wave.formations = {spec};
    return config;
}

/// Same as hazardConfig() but with a silent profile so tests can place rocks
/// by hand without the director spawning anything.
GameplayConfig manualConfig() {
    GameplayConfig config = hazardConfig();
    config.hazards.profiles = {makeProfile("silent", 0.0f, 2.0f, 2.0f, 0.0f, 1.0f, 0.0f, 1.0f,
                                           0.0f, 0.0f, HazardMovement::Drift, 0.0f, 0.0f)};
    return config;
}

Hazard makeHazard(HazardSize size, HazardTemperature temperature, glm::vec2 position,
                  glm::vec2 velocity = {0.0f, 0.0f}) {
    const HazardBand band = hazardBand(1);
    const HazardSizeStats& stats = size == HazardSize::Big     ? band.big
                                   : size == HazardSize::Small ? band.small
                                                               : band.fragment;
    Hazard hazard;
    hazard.size = size;
    hazard.temperature = temperature;
    hazard.position = position;
    hazard.velocity = velocity;
    hazard.radius = stats.radius;
    hazard.visualDiameter = stats.visualDiameter;
    hazard.maxHealth = stats.health;
    hazard.health = stats.health;
    hazard.scoreValue = stats.score;
    hazard.band = 1;
    hazard.lifetime = 18.0f;
    return hazard;
}

Projectile makeShot(glm::vec2 position, int damage, int pierce = 1) {
    Projectile shot;
    shot.position = position;
    shot.velocity = {0.0f, 0.0f};
    shot.radius = 0.22f;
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

int countAlive(const GameSession& session, HazardSize size) {
    int count = 0;
    for (const Hazard& hazard : session.hazards().hazards()) {
        if (hazard.alive && hazard.size == size) {
            ++count;
        }
    }
    return count;
}

const Hazard* firstAlive(const GameSession& session) {
    for (const Hazard& hazard : session.hazards().hazards()) {
        if (hazard.alive) {
            return &hazard;
        }
    }
    return nullptr;
}

}  // namespace

// --- Statistics, catalogue and configuration --------------------------------

TEST(HazardStats, BandTableMatchesDesign) {
    const HazardBand b1 = hazardBand(1);
    EXPECT_EQ(b1.big.health, 54);
    EXPECT_FLOAT_EQ(b1.big.radius, 29.0f / 40.0f);
    EXPECT_FLOAT_EQ(b1.big.visualDiameter, 68.0f / 40.0f);
    EXPECT_EQ(b1.big.score, 90);
    EXPECT_EQ(b1.small.health, 14);
    EXPECT_FLOAT_EQ(b1.small.radius, 14.0f / 40.0f);
    EXPECT_FLOAT_EQ(b1.small.visualDiameter, 34.0f / 40.0f);
    EXPECT_EQ(b1.small.score, 25);
    EXPECT_EQ(b1.fragment.health, 6);
    EXPECT_FLOAT_EQ(b1.fragment.radius, 9.0f / 40.0f);
    EXPECT_EQ(b1.fragment.score, 10);

    EXPECT_EQ(hazardBand(2).big.health, 54);
    EXPECT_EQ(hazardBand(3).big.health, 76);
    EXPECT_EQ(hazardBand(4).small.health, 20);
    EXPECT_EQ(hazardBand(5).small.health, 27);
    EXPECT_EQ(hazardBand(6).fragment.health, 12);
    EXPECT_EQ(hazardBand(7).small.health, 36);
    EXPECT_EQ(hazardBand(8).fragment.health, 16);
    EXPECT_EQ(hazardBand(9).big.health, 182);
    EXPECT_EQ(hazardBand(10).big.health, 182);
    EXPECT_EQ(hazardBand(10).big.score, 240);
    EXPECT_EQ(hazardBand(10).small.score, 70);
    EXPECT_EQ(hazardBand(10).fragment.score, 30);
    EXPECT_EQ(hazardBand(0).big.health, 54);
    EXPECT_EQ(hazardBand(99).big.health, 182);

    const TemperatureModifiers cold = hazardTemperatureModifiers(HazardTemperature::Cold);
    EXPECT_FLOAT_EQ(cold.health, 1.0f);
    EXPECT_FLOAT_EQ(cold.speed, 1.0f);
    EXPECT_FLOAT_EQ(cold.score, 1.0f);
    const TemperatureModifiers ember = hazardTemperatureModifiers(HazardTemperature::Ember);
    EXPECT_FLOAT_EQ(ember.health, 1.15f);
    EXPECT_FLOAT_EQ(ember.speed, 1.10f);
    EXPECT_FLOAT_EQ(ember.score, 1.20f);
    const TemperatureModifiers solar = hazardTemperatureModifiers(HazardTemperature::Solar);
    EXPECT_FLOAT_EQ(solar.health, 1.30f);
    EXPECT_FLOAT_EQ(solar.speed, 1.18f);
    EXPECT_FLOAT_EQ(solar.score, 1.40f);
}

TEST(HazardProfiles, DefaultCatalogueMatchesDesign) {
    const std::vector<HazardProfile> profiles = defaultHazardProfiles();
    ASSERT_EQ(profiles.size(), 10u);
    const char* ids[10] = {"cold_sparse", "cold_crossing",  "cold_dense",  "ring_converging",
                           "shatterveil_mix", "mixed_temperature", "ember_stream",
                           "ember_alternating", "ember_dense", "solar_heated"};
    for (std::size_t i = 0; i < profiles.size(); ++i) {
        SCOPED_TRACE(profiles[i].id);
        EXPECT_EQ(profiles[i].id, ids[i]);
        EXPECT_NEAR(profiles[i].mixBig + profiles[i].mixSmall + profiles[i].mixFragment, 1.0f,
                    1e-5f);
        EXPECT_NEAR(profiles[i].tempCold + profiles[i].tempEmber + profiles[i].tempSolar, 1.0f,
                    1e-5f);
        EXPECT_GT(profiles[i].speedMax, profiles[i].speedMin);
        EXPECT_GT(profiles[i].density, 0.0f);
    }

    EXPECT_FLOAT_EQ(profiles[0].density, 0.85f);
    EXPECT_FLOAT_EQ(profiles[0].speedMin, 95.0f / 40.0f);
    EXPECT_FLOAT_EQ(profiles[0].speedMax, 145.0f / 40.0f);
    EXPECT_FLOAT_EQ(profiles[0].mixBig, 0.20f);
    EXPECT_FLOAT_EQ(profiles[0].mixSmall, 0.65f);
    EXPECT_FLOAT_EQ(profiles[0].mixFragment, 0.15f);
    EXPECT_EQ(profiles[0].movement, HazardMovement::Drift);
    EXPECT_FLOAT_EQ(profiles[0].angleMinDeg, -12.0f);
    EXPECT_FLOAT_EQ(profiles[0].angleMaxDeg, 12.0f);

    EXPECT_EQ(profiles[1].movement, HazardMovement::Crossing);
    EXPECT_EQ(profiles[2].movement, HazardMovement::Cluster);
    EXPECT_EQ(profiles[3].movement, HazardMovement::Converging);
    EXPECT_FLOAT_EQ(profiles[3].angleMinDeg, 20.0f);
    EXPECT_FLOAT_EQ(profiles[3].angleMaxDeg, 32.0f);
    EXPECT_FLOAT_EQ(profiles[4].tempCold, 0.60f);
    EXPECT_FLOAT_EQ(profiles[4].tempEmber, 0.40f);
    EXPECT_FLOAT_EQ(profiles[5].tempCold, 0.55f);
    EXPECT_FLOAT_EQ(profiles[5].tempEmber, 0.45f);
    EXPECT_EQ(profiles[6].movement, HazardMovement::Crossing);
    EXPECT_EQ(profiles[7].movement, HazardMovement::Alternating);
    EXPECT_FLOAT_EQ(profiles[7].angleMinDeg, 30.0f);
    EXPECT_FLOAT_EQ(profiles[7].angleMaxDeg, 30.0f);
    EXPECT_FLOAT_EQ(profiles[9].tempSolar, 1.0f);
    EXPECT_FLOAT_EQ(profiles[9].density, 1.96f);
    EXPECT_FLOAT_EQ(profiles[9].speedMin, 155.0f / 40.0f);
    EXPECT_FLOAT_EQ(profiles[9].speedMax, 230.0f / 40.0f);

    EXPECT_NE(findHazardProfile(profiles, "ember_stream"), nullptr);
    EXPECT_EQ(findHazardProfile(profiles, "ember_stream")->movement, HazardMovement::Crossing);
    EXPECT_EQ(findHazardProfile(profiles, "unknown_profile"), nullptr);
}

TEST(HazardProfiles, NamesAndParsingRoundTrip) {
    HazardMovement movement = HazardMovement::Drift;
    ASSERT_TRUE(parseHazardMovement("ricochet", &movement));
    EXPECT_EQ(movement, HazardMovement::Ricochet);
    EXPECT_STREQ(hazardMovementName(movement), "ricochet");
    EXPECT_FALSE(parseHazardMovement("warp", &movement));
    for (HazardMovement m : {HazardMovement::Drift, HazardMovement::Crossing,
                             HazardMovement::Cluster, HazardMovement::Converging,
                             HazardMovement::Alternating, HazardMovement::Ricochet}) {
        HazardMovement parsed = HazardMovement::Drift;
        ASSERT_TRUE(parseHazardMovement(hazardMovementName(m), &parsed));
        EXPECT_EQ(parsed, m);
    }

    HazardSize size = HazardSize::Big;
    ASSERT_TRUE(parseHazardSize("fragment", &size));
    EXPECT_EQ(size, HazardSize::Fragment);
    EXPECT_STREQ(hazardSizeName(size), "fragment");
    EXPECT_FALSE(parseHazardSize("huge", &size));
    for (HazardSize s : {HazardSize::Big, HazardSize::Small, HazardSize::Fragment}) {
        HazardSize parsed = HazardSize::Big;
        ASSERT_TRUE(parseHazardSize(hazardSizeName(s), &parsed));
        EXPECT_EQ(parsed, s);
    }

    HazardTemperature temperature = HazardTemperature::Cold;
    ASSERT_TRUE(parseHazardTemperature("solar", &temperature));
    EXPECT_EQ(temperature, HazardTemperature::Solar);
    EXPECT_STREQ(hazardTemperatureName(temperature), "solar");
    EXPECT_FALSE(parseHazardTemperature("plasma", &temperature));
    for (HazardTemperature t :
         {HazardTemperature::Cold, HazardTemperature::Ember, HazardTemperature::Solar}) {
        HazardTemperature parsed = HazardTemperature::Cold;
        ASSERT_TRUE(parseHazardTemperature(hazardTemperatureName(t), &parsed));
        EXPECT_EQ(parsed, t);
    }
}

TEST(HazardConfig, ProfileFollowsChapterBandAndWraps) {
    const HazardConfig config;
    EXPECT_EQ(config.profileForWave(1).id, "cold_sparse");
    EXPECT_EQ(config.profileForWave(10).id, "cold_sparse");
    EXPECT_EQ(config.profileForWave(11).id, "cold_crossing");
    EXPECT_EQ(config.profileForWave(41).id, "shatterveil_mix");
    EXPECT_EQ(config.profileForWave(50).id, "shatterveil_mix");
    EXPECT_EQ(config.profileForWave(91).id, "solar_heated");
    EXPECT_EQ(config.profileForWave(101).id, "solar_heated");
    EXPECT_EQ(config.profileForWave(0).id, "cold_sparse");

    HazardConfig empty;
    empty.profiles.clear();
    EXPECT_EQ(empty.profileForWave(3).id, "cold_sparse");
}

TEST(HazardConfig, ShippedJsonMatchesBuiltInDefaults) {
    const std::filesystem::path path = findRepoPath("assets/data/gameplay.json");
    ASSERT_FALSE(path.empty());
    GameplayConfig config;
    std::string error;
    ASSERT_TRUE(GameplayConfig::loadFromFile(path, &config, &error)) << error;

    const HazardConfig& hazards = config.hazards;
    EXPECT_TRUE(hazards.enabled);
    EXPECT_EQ(hazards.poolCapacity, 96);
    EXPECT_FLOAT_EQ(hazards.contactGrace, 0.30f);
    EXPECT_FLOAT_EQ(hazards.retirementMargin, 1.2f);
    EXPECT_FLOAT_EQ(hazards.maxLifetime, 18.0f);
    EXPECT_FLOAT_EQ(hazards.coopHealthScale, 1.28f);
    EXPECT_FLOAT_EQ(hazards.coopDensityScale, 1.06f);

    const std::vector<HazardProfile> defaults = defaultHazardProfiles();
    ASSERT_EQ(hazards.profiles.size(), defaults.size());
    for (std::size_t i = 0; i < defaults.size(); ++i) {
        SCOPED_TRACE(defaults[i].id);
        const HazardProfile& want = defaults[i];
        const HazardProfile& got = hazards.profiles[i];
        EXPECT_EQ(got.id, want.id);
        EXPECT_FLOAT_EQ(got.density, want.density);
        EXPECT_FLOAT_EQ(got.speedMin, want.speedMin);
        EXPECT_FLOAT_EQ(got.speedMax, want.speedMax);
        EXPECT_FLOAT_EQ(got.mixBig, want.mixBig);
        EXPECT_FLOAT_EQ(got.mixSmall, want.mixSmall);
        EXPECT_FLOAT_EQ(got.mixFragment, want.mixFragment);
        EXPECT_FLOAT_EQ(got.tempCold, want.tempCold);
        EXPECT_FLOAT_EQ(got.tempEmber, want.tempEmber);
        EXPECT_FLOAT_EQ(got.tempSolar, want.tempSolar);
        EXPECT_EQ(got.movement, want.movement);
        EXPECT_FLOAT_EQ(got.angleMinDeg, want.angleMinDeg);
        EXPECT_FLOAT_EQ(got.angleMaxDeg, want.angleMaxDeg);
    }
}

TEST(HazardConfig, RejectsMalformedJsonAndNormalisesValidInput) {
    GameplayConfig config;
    std::string error;
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"hazards": {"enabled": true, "profiles": [{"id": "x", "movement": "warp"}]}})",
        &config, &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"hazards": {"profiles": [{"id": "x", "mix": [1, 2]}]}})", &config, &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"hazards": {"profiles": [{"id": "x", "temperature": 3}]}})", &config, &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(R"({"hazards": {"profiles": []}})", &config,
                                              &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(R"({"hazards": {"enabled": "yes"}})", &config,
                                              &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(R"({"hazards": {"profiles": [{"id": ""}]}})",
                                              &config, &error));

    ASSERT_TRUE(GameplayConfig::loadFromJson(
        R"({"hazards": {"enabled": true, "profiles": [{"id": "test", "density": 2.0,)"
        R"( "speedMin": 1.0, "speedMax": 3.0, "mix": [2, 1, 1],)"
        R"( "temperature": {"cold": 1, "ember": 1}, "movement": "ricochet",)"
        R"( "angleMinDeg": 10.0, "angleMaxDeg": -10.0}]}})",
        &config, &error))
        << error;
    EXPECT_TRUE(config.hazards.enabled);
    ASSERT_EQ(config.hazards.profiles.size(), 1u);
    const HazardProfile& profile = config.hazards.profiles[0];
    EXPECT_EQ(profile.id, "test");
    EXPECT_FLOAT_EQ(profile.density, 2.0f);
    EXPECT_FLOAT_EQ(profile.mixBig, 0.5f);
    EXPECT_FLOAT_EQ(profile.mixSmall, 0.25f);
    EXPECT_FLOAT_EQ(profile.mixFragment, 0.25f);
    EXPECT_FLOAT_EQ(profile.tempCold, 0.5f);
    EXPECT_FLOAT_EQ(profile.tempEmber, 0.5f);
    EXPECT_FLOAT_EQ(profile.tempSolar, 0.0f);
    EXPECT_EQ(profile.movement, HazardMovement::Ricochet);
    EXPECT_FLOAT_EQ(profile.angleMinDeg, -10.0f);
    EXPECT_FLOAT_EQ(profile.angleMaxDeg, 10.0f);
}

// --- Pool -------------------------------------------------------------------

TEST(HazardPool, SpawnRetireClearAndCapacity) {
    HazardPool pool;
    pool.initialize(3);
    EXPECT_EQ(pool.capacity(), 3u);
    EXPECT_EQ(pool.activeCount(), 0u);

    const Hazard prototype = makeHazard(HazardSize::Small, HazardTemperature::Cold, {0.0f, 0.0f});
    const int a = pool.spawn(prototype);
    const int b = pool.spawn(prototype);
    const int c = pool.spawn(prototype);
    EXPECT_EQ(a, 0);
    EXPECT_EQ(b, 1);
    EXPECT_EQ(c, 2);
    EXPECT_EQ(pool.activeCount(), 3u);
    EXPECT_EQ(pool.spawn(prototype), -1);
    EXPECT_TRUE(pool.isAlive(1));
    EXPECT_FALSE(pool.isAlive(3));
    EXPECT_TRUE(pool.retire(1));
    EXPECT_FALSE(pool.retire(1));
    EXPECT_EQ(pool.activeCount(), 2u);
    EXPECT_GE(pool.spawn(prototype), 0);
    EXPECT_EQ(pool.activeCount(), 3u);
    pool.clear();
    EXPECT_EQ(pool.activeCount(), 0u);
    EXPECT_FALSE(pool.isAlive(0));

    HazardPool empty;
    EXPECT_EQ(empty.spawn(prototype), -1);
    EXPECT_FALSE(empty.retire(0));
}

// --- Director ---------------------------------------------------------------

TEST(HazardDirector, DisabledByDefaultDoesNotSpawn) {
    GameplayConfig config = GameplayConfig::defaults();
    EXPECT_FALSE(config.hazards.enabled);
    FormationSpec spec;
    spec.time = 1000.0f;
    spec.count = 1;
    config.wave.formations = {spec};
    GameSession session;
    session.initialize(config, 1);
    step(session, 300);
    EXPECT_EQ(session.hazards().activeCount(), 0u);
}

TEST(HazardDirector, SpawnsAboveTopBoundaryAndDriftsDown) {
    GameplayConfig config = hazardConfig();
    config.hazards.profiles = {makeProfile("test", 6.0f, 2.0f, 2.0f, 0.0f, 1.0f, 0.0f, 1.0f,
                                           0.0f, 0.0f, HazardMovement::Drift, 0.0f, 0.0f)};
    GameSession session;
    session.initialize(config, 1);
    step(session, 11);  // 6/s * 11/60 = 1.1 -> one root spawn
    ASSERT_EQ(session.hazards().activeCount(), 1u);
    const Hazard* hazard = firstAlive(session);
    ASSERT_NE(hazard, nullptr);
    // Spawned 40..100 reference px above the top edge (9 + 1.0..2.5), minus one
    // tick of integration.
    EXPECT_GT(hazard->position.y, 9.0f + 1.0f - 0.05f);
    EXPECT_LE(hazard->position.y, 9.0f + 2.5f);
    EXPECT_LT(hazard->velocity.y, 0.0f);
    EXPECT_NEAR(glm::length(hazard->velocity), 2.0f, 1e-4f);
    EXPECT_NEAR(hazard->velocity.x, 0.0f, 1e-4f);
    EXPECT_EQ(hazard->size, HazardSize::Small);
    EXPECT_EQ(hazard->temperature, HazardTemperature::Cold);
    EXPECT_EQ(hazard->band, 1);
    EXPECT_EQ(hazard->maxHealth, 14);
    EXPECT_EQ(hazard->health, 14);
    EXPECT_EQ(hazard->scoreValue, 25);
    EXPECT_FLOAT_EQ(hazard->radius, 14.0f / 40.0f);
    EXPECT_FLOAT_EQ(hazard->visualDiameter, 34.0f / 40.0f);
    EXPECT_FLOAT_EQ(hazard->lifetime, 18.0f);
    EXPECT_GE(std::abs(hazard->angularSpeed), 30.0f);
    EXPECT_LE(std::abs(hazard->angularSpeed), 85.0f);
    EXPECT_FALSE(hazard->ricochet);
    EXPECT_FALSE(hazard->alternating);
    EXPECT_FALSE(hazard->fromSplit);

    const float yBefore = hazard->position.y;
    step(session, 30);  // 0.5 s at 2.0 u/s
    EXPECT_NEAR(hazard->position.y, yBefore - 1.0f, 1e-3f);
}

TEST(HazardDirector, AppliesTemperatureAndCoopScaling) {
    GameplayConfig config = hazardConfig();
    config.hazards.profiles = {makeProfile("ember_big", 10.0f, 2.0f, 2.0f, 1.0f, 0.0f, 0.0f,
                                           0.0f, 1.0f, 0.0f, HazardMovement::Drift, 0.0f, 0.0f)};
    GameSession solo;
    solo.initialize(config, 1);
    step(solo, 8);  // 10/s * 8/60 = 1.33 -> one spawn
    ASSERT_EQ(solo.hazards().activeCount(), 1u);
    const Hazard* soloBig = firstAlive(solo);
    ASSERT_NE(soloBig, nullptr);
    EXPECT_EQ(soloBig->size, HazardSize::Big);
    EXPECT_EQ(soloBig->temperature, HazardTemperature::Ember);
    EXPECT_EQ(soloBig->maxHealth, static_cast<int>(std::lround(54.0f * 1.15f)));  // 62
    EXPECT_EQ(soloBig->scoreValue, 110);  // 90 * 1.20 = 108 -> nearest 5
    EXPECT_NEAR(glm::length(soloBig->velocity), 2.0f * 1.10f, 1e-4f);
    EXPECT_GE(std::abs(soloBig->angularSpeed), 12.0f);
    EXPECT_LE(std::abs(soloBig->angularSpeed), 38.0f);

    GameSession coop;
    coop.initialize(config, 2);
    step(coop, 8);
    ASSERT_GE(coop.hazards().activeCount(), 1u);
    const Hazard* coopBig = firstAlive(coop);
    ASSERT_NE(coopBig, nullptr);
    EXPECT_EQ(coopBig->maxHealth, static_cast<int>(std::lround(54.0f * 1.15f * 1.28f)));  // 79
    EXPECT_EQ(coopBig->scoreValue, 110);
}

TEST(HazardDirector, ClusterSpawnsTwoToFourRelatedRocks) {
    GameplayConfig config = hazardConfig();
    config.hazards.profiles = {makeProfile("cluster", 1.0f, 2.0f, 2.0f, 0.0f, 1.0f, 0.0f, 1.0f,
                                           0.0f, 0.0f, HazardMovement::Cluster, -18.0f, 18.0f)};
    GameSession session;
    session.initialize(config, 1);
    step(session, 62);  // 1.03 spawn events
    EXPECT_GE(session.hazards().activeCount(), 2u);
    EXPECT_LE(session.hazards().activeCount(), 4u);
    for (const Hazard& hazard : session.hazards().hazards()) {
        if (!hazard.alive) {
            continue;
        }
        EXPECT_LT(hazard.velocity.y, 0.0f);
        EXPECT_LE(std::abs(hazard.velocity.x), 2.0f * std::sin(24.0f * 0.0174532925f) + 1e-3f);
    }
}

TEST(HazardDirector, RespectsActiveAndBigCaps) {
    GameplayConfig config = hazardConfig();
    config.hazards.profiles = {makeProfile("big_cap", 100.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f,
                                           0.0f, 0.0f, HazardMovement::Drift, 0.0f, 0.0f)};
    GameSession session;
    session.initialize(config, 1);
    step(session, 60);
    EXPECT_EQ(session.hazards().activeCount(), 48u);
    EXPECT_EQ(countAlive(session, HazardSize::Big), 8);
    EXPECT_EQ(countAlive(session, HazardSize::Small), 40);
}

TEST(HazardDirector, AlternatingStreamFlipsEveryFourSeconds) {
    GameplayConfig config = manualConfig();
    GameSession session;
    session.initialize(config, 1);
    Hazard rock = makeHazard(HazardSize::Small, HazardTemperature::Cold, {0.0f, 9.0f},
                             {0.25f, -0.4330127f});
    rock.alternating = true;
    rock.lifetime = 30.0f;
    ASSERT_GE(session.hazards().spawn(rock), 0);

    step(session, 241);  // 4.0167 s -> first flip
    const Hazard* hazard = firstAlive(session);
    ASSERT_NE(hazard, nullptr);
    EXPECT_LT(hazard->velocity.x, 0.0f);
    EXPECT_NEAR(hazard->velocity.x, -0.25f, 1e-4f);
    EXPECT_LT(hazard->velocity.y, 0.0f);

    step(session, 241);  // another 4.0167 s -> second flip
    hazard = firstAlive(session);
    ASSERT_NE(hazard, nullptr);
    EXPECT_NEAR(hazard->velocity.x, 0.25f, 1e-4f);
}

TEST(HazardDirector, AlternatingProfileUsesCurrentStreamSign) {
    GameplayConfig config = hazardConfig();
    config.hazards.profiles = {makeProfile("alt", 5.0f, 2.0f, 2.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
                                           0.0f, HazardMovement::Alternating, 30.0f, 30.0f)};
    GameSession session;
    session.initialize(config, 1);
    step(session, 13);  // 5/s * 13/60 = 1.08 -> one spawn
    ASSERT_EQ(session.hazards().activeCount(), 1u);
    const Hazard* hazard = firstAlive(session);
    ASSERT_NE(hazard, nullptr);
    EXPECT_TRUE(hazard->alternating);
    EXPECT_GT(hazard->velocity.x, 0.0f);  // +30 degrees leans right
    EXPECT_LT(hazard->velocity.y, 0.0f);
    EXPECT_NEAR(hazard->velocity.x / -hazard->velocity.y, std::tan(30.0f * 0.0174532925f),
                1e-3f);
}

TEST(HazardDirector, RicochetReflectsTwiceAndKeepsMovingDown) {
    GameplayConfig config = manualConfig();
    GameSession session;
    session.initialize(config, 1);

    // Left boundary: -16 + 0.35 = -15.65.
    Hazard rock = makeHazard(HazardSize::Small, HazardTemperature::Cold, {-15.62f, 0.0f},
                             {-3.0f, -2.0f});
    rock.ricochet = true;
    ASSERT_GE(session.hazards().spawn(rock), 0);
    step(session, 1);
    Hazard* hazard = &session.hazards().hazards()[0];
    ASSERT_TRUE(hazard->alive);
    EXPECT_EQ(hazard->reflections, 1);
    EXPECT_NEAR(hazard->position.x, -15.65f, 1e-4f);
    EXPECT_NEAR(hazard->velocity.x, 3.0f * 0.92f, 1e-4f);
    EXPECT_NEAR(hazard->velocity.y, -2.0f, 1e-4f);

    // Right boundary: 16 - 0.35 = 15.65, second reflection allowed.
    hazard->position = {15.62f, 0.0f};
    hazard->velocity = {3.0f, -2.0f};
    step(session, 1);
    EXPECT_EQ(hazard->reflections, 2);
    EXPECT_NEAR(hazard->position.x, 15.65f, 1e-4f);
    EXPECT_NEAR(hazard->velocity.x, -3.0f * 0.92f, 1e-4f);
    EXPECT_NEAR(hazard->velocity.y, -2.0f, 1e-4f);

    // Third contact is not reflected (cap of two).
    hazard->position = {15.62f, 0.0f};
    hazard->velocity = {3.0f, -2.0f};
    step(session, 1);
    EXPECT_EQ(hazard->reflections, 2);
    EXPECT_NEAR(hazard->position.x, 15.67f, 1e-4f);
    EXPECT_NEAR(hazard->velocity.x, 3.0f, 1e-4f);

    // Reflection always keeps the rock moving downward.
    Hazard up = makeHazard(HazardSize::Small, HazardTemperature::Cold, {15.62f, 0.0f},
                           {3.0f, 0.5f});
    up.ricochet = true;
    GameSession second;
    second.initialize(config, 1);
    ASSERT_GE(second.hazards().spawn(up), 0);
    step(second, 1);
    const Hazard* clamped = firstAlive(second);
    ASSERT_NE(clamped, nullptr);
    EXPECT_LE(clamped->velocity.y, -1.125f + 1e-4f);
}

TEST(HazardDirector, RetiresAtLifetimeAndBeyondRetirementMargin) {
    GameplayConfig config = manualConfig();
    GameSession session;
    session.initialize(config, 1);

    Hazard old = makeHazard(HazardSize::Small, HazardTemperature::Cold, {0.0f, 0.0f});
    old.lifetime = 0.5f;
    ASSERT_GE(session.hazards().spawn(old), 0);
    step(session, 31);  // 0.5167 s
    EXPECT_EQ(session.hazards().activeCount(), 0u);
    EXPECT_EQ(session.score(), 0);
    EXPECT_EQ(countEvents(session, GameEventType::HazardDestroyed), 0);

    // Small radius 0.35, margin 1.2: bottom retirement edge is -10.55.
    Hazard below = makeHazard(HazardSize::Small, HazardTemperature::Cold, {0.0f, -10.56f},
                              {0.0f, -1.0f});
    ASSERT_GE(session.hazards().spawn(below), 0);
    step(session, 1);
    EXPECT_EQ(session.hazards().activeCount(), 0u);

    Hazard inside = makeHazard(HazardSize::Small, HazardTemperature::Cold, {0.0f, -10.30f},
                               {0.0f, -1.0f});
    ASSERT_GE(session.hazards().spawn(inside), 0);
    step(session, 1);
    EXPECT_EQ(session.hazards().activeCount(), 1u);
    EXPECT_EQ(session.score(), 0);
}

// --- Weapon interaction -----------------------------------------------------

TEST(HazardCollision, ProjectileDestroysSmallRockAndAwardsScore) {
    GameplayConfig config = manualConfig();
    GameSession session;
    session.initialize(config, 1);
    Hazard rock = makeHazard(HazardSize::Small, HazardTemperature::Cold, {0.0f, 5.0f});
    ASSERT_GE(session.hazards().spawn(rock), 0);
    ASSERT_TRUE(session.projectiles().spawn(makeShot({0.0f, 5.0f}, 20)));

    step(session, 1);
    EXPECT_EQ(session.hazards().activeCount(), 0u);
    EXPECT_EQ(session.score(), 25);
    EXPECT_EQ(session.player(0).damageDealt(), 20);
    const GameEvent* destroyed = findEvent(session, GameEventType::HazardDestroyed);
    ASSERT_NE(destroyed, nullptr);
    EXPECT_EQ(destroyed->value, 25);
    EXPECT_EQ(destroyed->archetype, static_cast<int>(HazardSize::Small));
    EXPECT_EQ(destroyed->temperature, static_cast<int>(HazardTemperature::Cold));
    EXPECT_EQ(destroyed->playerIndex, 0);
    EXPECT_EQ(countEvents(session, GameEventType::HazardHit), 1);
    EXPECT_EQ(session.projectiles().activeCount(), 0u);
    EXPECT_EQ(session.pickups().activeCount(), 0u);
}

TEST(HazardCollision, SameShotNeverDamagesOneRockTwice) {
    GameplayConfig config = manualConfig();
    GameSession session;
    session.initialize(config, 1);
    Hazard rock = makeHazard(HazardSize::Small, HazardTemperature::Cold, {0.0f, 5.0f});
    ASSERT_GE(session.hazards().spawn(rock), 0);
    ASSERT_TRUE(session.projectiles().spawn(makeShot({0.0f, 5.0f}, 5, 3)));

    step(session, 1);
    const Hazard* hazard = firstAlive(session);
    ASSERT_NE(hazard, nullptr);
    EXPECT_EQ(hazard->health, 9);
    const Projectile& shot = session.projectiles().projectiles()[0];
    EXPECT_TRUE(shot.alive);
    EXPECT_EQ(shot.pierce, 2);

    step(session, 1);  // still overlapping, but the rock is already marked
    hazard = firstAlive(session);
    ASSERT_NE(hazard, nullptr);
    EXPECT_EQ(hazard->health, 9);
    EXPECT_EQ(session.projectiles().projectiles()[0].pierce, 2);
    EXPECT_EQ(session.score(), 0);
}

TEST(HazardCollision, BigRockSplitsIntoThreeSmallChildren) {
    GameplayConfig config = manualConfig();
    GameSession session;
    session.initialize(config, 1);
    Hazard big = makeHazard(HazardSize::Big, HazardTemperature::Ember, {0.0f, 3.0f});
    big.scoreValue = 110;  // ember score as produced by the director (90 * 1.20 -> 110)
    ASSERT_GE(session.hazards().spawn(big), 0);
    ASSERT_TRUE(session.projectiles().spawn(makeShot({0.0f, 3.0f}, 60)));

    step(session, 1);
    EXPECT_EQ(session.hazards().activeCount(), 3u);
    EXPECT_EQ(countAlive(session, HazardSize::Big), 0);
    EXPECT_EQ(countAlive(session, HazardSize::Small), 3);
    EXPECT_EQ(session.score(), 110);  // 90 * 1.20 rounded to nearest 5

    const GameEvent* destroyed = findEvent(session, GameEventType::HazardDestroyed);
    ASSERT_NE(destroyed, nullptr);
    EXPECT_EQ(destroyed->value, 110);
    EXPECT_EQ(destroyed->archetype, static_cast<int>(HazardSize::Big));
    EXPECT_EQ(destroyed->temperature, static_cast<int>(HazardTemperature::Ember));

    const float expectedOffset = 29.0f / 40.0f * 0.55f;
    int childIndex = 0;
    glm::vec2 previousOffset{0.0f, 0.0f};
    for (const Hazard& child : session.hazards().hazards()) {
        if (!child.alive) {
            continue;
        }
        SCOPED_TRACE("child " + std::to_string(childIndex));
        EXPECT_EQ(child.size, HazardSize::Small);
        EXPECT_EQ(child.temperature, HazardTemperature::Ember);
        EXPECT_EQ(child.band, 1);
        EXPECT_TRUE(child.fromSplit);
        EXPECT_FLOAT_EQ(child.contactGrace, config.hazards.contactGrace);
        EXPECT_EQ(child.maxHealth, static_cast<int>(std::lround(14.0f * 1.15f)));  // 16
        EXPECT_EQ(child.health, child.maxHealth);
        EXPECT_EQ(child.scoreValue, 30);  // 25 * 1.20
        EXPECT_LT(child.velocity.y, 0.0f);
        EXPECT_LE(child.velocity.y, -1.125f);
        const float speed = glm::length(child.velocity);
        // Outward impulse 65..105 px/s plus inherited velocity, then clamped to
        // keep at least 45 px/s downward (which can shorten an upward impulse).
        EXPECT_GE(speed, 1.125f - 1e-3f);
        EXPECT_LE(speed, 2.625f + 1e-3f);
        EXPECT_GE(std::abs(child.angularSpeed), 30.0f);
        EXPECT_LE(std::abs(child.angularSpeed), 85.0f);

        const glm::vec2 offset = child.position - big.position;
        EXPECT_NEAR(glm::length(offset), expectedOffset, 1e-3f);
        if (childIndex == 1) {
            const float angle = std::acos(std::clamp(
                glm::dot(previousOffset, offset) / (glm::length(previousOffset) * glm::length(offset)),
                -1.0f, 1.0f));
            EXPECT_NEAR(angle, 2.0943951f, 1e-3f);  // ~120 degrees apart
        }
        previousOffset = offset;
        ++childIndex;
    }
    EXPECT_EQ(childIndex, 3);

    // Children are shootable immediately and do not split again.
    const Hazard* child = firstAlive(session);
    ASSERT_NE(child, nullptr);
    const glm::vec2 childPosition = child->position;
    session.clearEvents();
    ASSERT_TRUE(session.projectiles().spawn(makeShot(childPosition, 50)));
    step(session, 1);
    EXPECT_EQ(session.hazards().activeCount(), 2u);
    EXPECT_EQ(countAlive(session, HazardSize::Small), 2);
    EXPECT_EQ(session.score(), 110 + 30);
    EXPECT_EQ(countEvents(session, GameEventType::HazardDestroyed), 1);
}

TEST(HazardCollision, PiercingShotDoesNotHitChildrenOfSameResolution) {
    GameplayConfig config = manualConfig();
    GameSession session;
    session.initialize(config, 1);
    Hazard big = makeHazard(HazardSize::Big, HazardTemperature::Cold, {0.0f, 3.0f});
    ASSERT_GE(session.hazards().spawn(big), 0);
    ASSERT_TRUE(session.projectiles().spawn(makeShot({0.0f, 3.0f}, 60, 3)));

    step(session, 1);
    EXPECT_EQ(countAlive(session, HazardSize::Small), 3);
    for (const Hazard& child : session.hazards().hazards()) {
        if (child.alive) {
            EXPECT_EQ(child.health, child.maxHealth);
        }
    }
    EXPECT_EQ(session.score(), 90);
    const Projectile& shot = session.projectiles().projectiles()[0];
    EXPECT_TRUE(shot.alive);
    EXPECT_EQ(shot.pierce, 2);  // consumed by the Big rock only
}

TEST(HazardCollision, SplashDoesNotRecursivelyHitChildren) {
    GameplayConfig config = manualConfig();
    GameSession session;
    session.initialize(config, 1);
    Hazard big = makeHazard(HazardSize::Big, HazardTemperature::Cold, {0.0f, 3.0f});
    ASSERT_GE(session.hazards().spawn(big), 0);
    Projectile shot = makeShot({0.0f, 3.0f}, 60);
    shot.splashRadius = 4.0f;
    shot.splashDamageScale = 1.0f;
    ASSERT_TRUE(session.projectiles().spawn(shot));

    step(session, 1);
    EXPECT_EQ(countAlive(session, HazardSize::Small), 3);
    for (const Hazard& child : session.hazards().hazards()) {
        if (child.alive) {
            EXPECT_EQ(child.health, child.maxHealth);
        }
    }
    EXPECT_EQ(session.score(), 90);
    EXPECT_EQ(countEvents(session, GameEventType::ProjectileBurst), 1);
}

TEST(HazardCollision, ChainArcsBetweenNearbyRocks) {
    GameplayConfig config = manualConfig();
    GameSession session;
    session.initialize(config, 1);
    Hazard first = makeHazard(HazardSize::Small, HazardTemperature::Cold, {0.0f, 5.0f});
    Hazard second = makeHazard(HazardSize::Small, HazardTemperature::Cold, {1.5f, 5.0f});
    ASSERT_GE(session.hazards().spawn(first), 0);
    ASSERT_GE(session.hazards().spawn(second), 0);
    Projectile shot = makeShot({0.0f, 5.0f}, 10);
    shot.chainCount = 1;
    shot.chainRange = 3.0f;
    shot.chainDamageScale = 1.0f;
    ASSERT_TRUE(session.projectiles().spawn(shot));

    step(session, 1);
    EXPECT_EQ(session.hazards().activeCount(), 2u);
    for (const Hazard& hazard : session.hazards().hazards()) {
        if (hazard.alive) {
            EXPECT_EQ(hazard.health, 4);
        }
    }
    EXPECT_EQ(countEvents(session, GameEventType::HazardHit), 2);
    EXPECT_EQ(session.score(), 0);
}

// --- Contact with players ---------------------------------------------------

TEST(HazardCollision, ContactDamagesPlayerOnceConsumesRockAndNeverSplits) {
    GameplayConfig config = manualConfig();
    GameSession session;
    session.initialize(config, 1);
    const glm::vec2 playerPosition = session.player(0).position();
    Hazard big = makeHazard(HazardSize::Big, HazardTemperature::Cold, playerPosition);
    ASSERT_GE(session.hazards().spawn(big), 0);

    step(session, 1);
    EXPECT_EQ(session.hazards().activeCount(), 0u);
    EXPECT_EQ(countAlive(session, HazardSize::Small), 0);
    EXPECT_EQ(session.score(), 0);
    EXPECT_EQ(session.player(0).shield(), 20);  // 50 shield - 30 collision damage
    EXPECT_EQ(session.player(0).health(), 100);
    EXPECT_EQ(session.pickups().activeCount(), 0u);
    EXPECT_EQ(countEvents(session, GameEventType::PlayerHit), 1);
    const GameEvent* destroyed = findEvent(session, GameEventType::HazardDestroyed);
    ASSERT_NE(destroyed, nullptr);
    EXPECT_EQ(destroyed->value, 0);
    EXPECT_EQ(destroyed->archetype, static_cast<int>(HazardSize::Big));
}

TEST(HazardCollision, InvulnerablePlayerDoesNotConsumeRock) {
    GameplayConfig config = manualConfig();
    config.rules.initialInvulnerability = 1.5f;
    GameSession session;
    session.initialize(config, 1);
    Hazard rock = makeHazard(HazardSize::Small, HazardTemperature::Cold,
                             session.player(0).position());
    ASSERT_GE(session.hazards().spawn(rock), 0);

    step(session, 1);
    EXPECT_EQ(session.hazards().activeCount(), 1u);
    EXPECT_EQ(session.player(0).shield(), 50);
    EXPECT_EQ(session.score(), 0);

    step(session, 100);  // invulnerability expires; the overlapping rock then hits
    EXPECT_EQ(session.hazards().activeCount(), 0u);
    EXPECT_EQ(session.player(0).shield(), 20);
}

TEST(HazardCollision, ContactGraceBlocksContactUntilItElapses) {
    GameplayConfig config = manualConfig();
    GameSession session;
    session.initialize(config, 1);
    Hazard rock = makeHazard(HazardSize::Big, HazardTemperature::Cold, session.player(0).position());
    rock.contactGrace = 0.2f;
    ASSERT_GE(session.hazards().spawn(rock), 0);

    step(session, 1);
    EXPECT_EQ(session.hazards().activeCount(), 1u);
    EXPECT_EQ(session.player(0).shield(), 50);

    step(session, 10);  // 11 frames = 0.183 s, still inside the grace window
    EXPECT_EQ(session.hazards().activeCount(), 1u);
    EXPECT_EQ(session.player(0).shield(), 50);

    step(session, 2);  // 13 frames = 0.2167 s
    EXPECT_EQ(session.hazards().activeCount(), 0u);
    EXPECT_EQ(session.player(0).shield(), 20);
}

TEST(HazardCollision, EarliestContactWinsInCoop) {
    GameplayConfig config = manualConfig();
    config.tuning.spawnP1 = {-0.1f, -6.0f};
    config.tuning.spawnP2 = {0.1f, -6.0f};
    GameSession session;
    session.initialize(config, 2);
    // Overlaps both ships; player 1 sits closer to the centre, so it is the
    // earliest contact and the consumed rock cannot damage player 0 as well.
    Hazard rock = makeHazard(HazardSize::Big, HazardTemperature::Cold, {0.02f, -6.0f});
    ASSERT_GE(session.hazards().spawn(rock), 0);

    step(session, 1);
    EXPECT_EQ(session.hazards().activeCount(), 0u);
    EXPECT_EQ(session.player(0).shield(), 50);
    EXPECT_EQ(session.player(1).shield(), 20);
    EXPECT_EQ(countEvents(session, GameEventType::PlayerHit), 1);
}

TEST(HazardCollision, WaveCompletionRetiresRemainingRocksWithoutScore) {
    GameplayConfig config = GameplayConfig::defaults();
    config.rules.initialInvulnerability = 0.0f;
    config.wave.formations.clear();
    config.wave.clearDelay = 100.0f;
    config.wave.clearBonus = 0;
    config.hazards.enabled = true;
    GameSession session;
    session.initialize(config, 1);
    Hazard rock = makeHazard(HazardSize::Small, HazardTemperature::Cold, {0.0f, 5.0f});
    ASSERT_GE(session.hazards().spawn(rock), 0);
    ASSERT_EQ(session.hazards().activeCount(), 1u);

    step(session, 1);
    EXPECT_EQ(session.waveState(), WaveState::Intermission);
    EXPECT_EQ(session.hazards().activeCount(), 0u);
    EXPECT_EQ(session.score(), 0);
    EXPECT_EQ(countEvents(session, GameEventType::HazardDestroyed), 0);
}
