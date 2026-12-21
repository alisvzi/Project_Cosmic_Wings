#include <gtest/gtest.h>

#include "gameplay/GameSession.h"
#include "gameplay/GameplayConfig.h"
#include "gameplay/Pickup.h"
#include "gameplay/Player.h"
#include "gameplay/Weapon.h"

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

void step(GameSession& session, const Inputs& inputs, int frames) {
    for (int i = 0; i < frames; ++i) {
        session.update(kDt, inputs);
    }
}

/// No invulnerability, no wave script, no random drops: tests add exactly the
/// enemies, pickups and rules they need.
GameplayConfig quietConfig() {
    GameplayConfig config = GameplayConfig::defaults();
    config.rules.initialInvulnerability = 0.0f;
    config.rules.respawnInvulnerability = 0.0f;
    config.wave.formations.clear();
    config.wave.clearDelay = 100.0f;
    config.wave.clearBonus = 0;
    config.pickups.dropChance = 0.0f;
    return config;
}

FormationSpec singleEnemy(EnemyArchetype archetype, glm::vec2 origin) {
    FormationSpec spec;
    spec.time = 0.0f;
    spec.archetype = archetype;
    spec.shape = FormationShape::Line;
    spec.count = 1;
    spec.origin = origin;
    spec.spacing = 1.0f;
    spec.swayAmplitude = 0.0f;
    spec.swayFrequency = 0.0f;
    return spec;
}

void makeDummyEnemy(GameplayConfig& config, int health) {
    config.enemies.drone.speed = 0.0f;
    config.enemies.drone.health = health;
    config.enemies.drone.fireInterval = 100.0f;
    config.enemies.drone.swayAmplitude = 0.0f;
    config.enemies.drone.swayFrequency = 0.0f;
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

void spawnPickupAtPlayer(GameSession& session, int playerIndex, Pickup pickup) {
    pickup.position = session.player(playerIndex).position();
    pickup.radius = session.config().pickups.pickupRadius;
    pickup.lifetime = session.config().pickups.lifetime;
    pickup.fallSpeed = 0.0f;
    pickup.swayAmplitude = 0.0f;
    pickup.swayFrequency = 0.0f;
    pickup.alive = false;
    ASSERT_GE(session.pickups().spawn(pickup), 0);
}

void fireOnce(GameSession& session, int playerIndex = 0) {
    Inputs inputs{};
    inputs[playerIndex].fire = true;
    session.update(kDt, inputs);
}

void givePower(GameSession& session, const GameplayConfig& config, int playerIndex,
               WeaponType type, int level) {
    Player& ship = session.player(playerIndex);
    const WeaponDef& def = config.weapons.forType(type);
    ship.equipWeapon(def);
    for (int i = 0; i < level; ++i) {
        ship.upgradeWeapon(def, config.weapons.maxLevel);
    }
}

}  // namespace

// --- Catalog -----------------------------------------------------------------

TEST(WeaponCatalog, DefaultsHaveElevenDistinctLevelsPerWeapon) {
    const WeaponCatalog catalog = defaultWeaponCatalog();
    EXPECT_EQ(catalog.starter, WeaponType::PulseRepeater);
    EXPECT_EQ(catalog.maxLevel, 10);

    for (int index = 0; index < kWeaponCount; ++index) {
        const WeaponDef& def = catalog.defs[static_cast<std::size_t>(index)];
        EXPECT_EQ(def.type, static_cast<WeaponType>(index));
        EXPECT_EQ(def.maxLevel(), 10);
        ASSERT_EQ(def.levels.size(), 11u);
        for (const WeaponLevel& level : def.levels) {
            EXPECT_FALSE(level.shots.empty());
        }
        // Upgrading changes the firing pattern, not only the damage number:
        // the maximum level always fires more projectiles than level 0.
        EXPECT_GT(def.level(10).shots.size(), def.level(0).shots.size());
    }

    const WeaponDef& pulse = catalog.forType(WeaponType::PulseRepeater);
    EXPECT_EQ(pulse.level(0).shots.size(), 1u);
    EXPECT_EQ(pulse.level(1).shots.size(), 2u);
    EXPECT_EQ(pulse.level(2).shots.size(), 3u);
    EXPECT_FLOAT_EQ(pulse.level(3).shots[0].angleDeg, -5.5f);
    EXPECT_FLOAT_EQ(pulse.level(4).shots[0].angleDeg, -11.5f);
    EXPECT_EQ(pulse.level(10).shots[0].visual, ShotVisual::Heavy);
    EXPECT_GT(pulse.level(10).shots[0].damageScale, 1.0f);

    const WeaponDef& lance = catalog.forType(WeaponType::PrismLance);
    EXPECT_EQ(lance.level(0).shots[0].pierce, 1);
    EXPECT_EQ(lance.level(2).shots[0].pierce, 2);
    EXPECT_EQ(lance.level(10).shots[1].pierce, 8);
    EXPECT_EQ(lance.level(10).shots[1].visual, ShotVisual::Heavy);

    const WeaponDef& mortar = catalog.forType(WeaponType::CinderMortar);
    EXPECT_GT(mortar.level(0).shots[0].splashRadius, 0.0f);
    EXPECT_GT(mortar.level(10).shots[1].splashRadius, mortar.level(0).shots[0].splashRadius);

    const WeaponDef& arc = catalog.forType(WeaponType::ArcCoil);
    EXPECT_EQ(arc.level(0).shots[0].chainCount, 1);
    EXPECT_EQ(arc.level(10).shots[0].chainCount, 7);
    EXPECT_GT(arc.level(10).shots[0].chainRange, arc.level(0).shots[0].chainRange);

    // Parse helpers round-trip.
    for (int index = 0; index < kWeaponCount; ++index) {
        const auto type = static_cast<WeaponType>(index);
        WeaponType parsed = WeaponType::PulseRepeater;
        EXPECT_TRUE(parseWeaponType(weaponId(type), &parsed));
        EXPECT_EQ(parsed, type);
        EXPECT_STREQ(weaponNameKey(type), catalog.forType(type).nameKey.c_str());
    }
    for (int index = 0; index <= static_cast<int>(ShotVisual::Arc); ++index) {
        const auto visual = static_cast<ShotVisual>(index);
        ShotVisual parsed = ShotVisual::Bolt;
        EXPECT_TRUE(parseShotVisual(shotVisualName(visual), &parsed));
        EXPECT_EQ(parsed, visual);
    }
    EXPECT_FALSE(parseWeaponType("plasma_rifle", nullptr));
    EXPECT_FALSE(parseShotVisual("laser", nullptr));
}

TEST(WeaponCatalog, ShippedJsonMatchesBuiltInDefaults) {
    const std::filesystem::path path = findRepoPath("assets/data/gameplay.json");
    ASSERT_FALSE(path.empty());
    GameplayConfig config;
    std::string error;
    ASSERT_TRUE(GameplayConfig::loadFromFile(path, &config, &error)) << error;

    const GameplayConfig defaults = GameplayConfig::defaults();
    const WeaponCatalog& expected = defaults.weapons;
    const WeaponCatalog& actual = config.weapons;
    EXPECT_EQ(actual.starter, expected.starter);
    EXPECT_EQ(actual.maxLevel, expected.maxLevel);

    for (int index = 0; index < kWeaponCount; ++index) {
        const WeaponDef& want = expected.defs[static_cast<std::size_t>(index)];
        const WeaponDef& got = actual.defs[static_cast<std::size_t>(index)];
        SCOPED_TRACE(want.id);
        EXPECT_EQ(got.type, want.type);
        EXPECT_EQ(got.id, want.id);
        EXPECT_EQ(got.nameKey, want.nameKey);
        EXPECT_EQ(got.accent, want.accent);
        EXPECT_EQ(got.box, want.box);
        EXPECT_EQ(got.ribbon, want.ribbon);
        EXPECT_FLOAT_EQ(got.baseDamage, want.baseDamage);
        EXPECT_FLOAT_EQ(got.fireInterval, want.fireInterval);
        EXPECT_FLOAT_EQ(got.projectileSpeed, want.projectileSpeed);
        EXPECT_FLOAT_EQ(got.projectileRadius, want.projectileRadius);
        EXPECT_FLOAT_EQ(got.projectileLifetime, want.projectileLifetime);
        EXPECT_FLOAT_EQ(got.heatPerShot, want.heatPerShot);
        EXPECT_EQ(got.giftScore, want.giftScore);
        EXPECT_FLOAT_EQ(got.splashDamageScale, want.splashDamageScale);
        EXPECT_FLOAT_EQ(got.chainDamageScale, want.chainDamageScale);
        ASSERT_EQ(got.levels.size(), want.levels.size());
        for (std::size_t l = 0; l < want.levels.size(); ++l) {
            SCOPED_TRACE("level " + std::to_string(l));
            const WeaponLevel& wantLevel = want.levels[l];
            const WeaponLevel& gotLevel = got.levels[l];
            ASSERT_EQ(gotLevel.shots.size(), wantLevel.shots.size());
            for (std::size_t s = 0; s < wantLevel.shots.size(); ++s) {
                SCOPED_TRACE("shot " + std::to_string(s));
                const ShotSpec& w = wantLevel.shots[s];
                const ShotSpec& g = gotLevel.shots[s];
                EXPECT_FLOAT_EQ(g.offsetX, w.offsetX);
                EXPECT_FLOAT_EQ(g.offsetY, w.offsetY);
                EXPECT_FLOAT_EQ(g.angleDeg, w.angleDeg);
                EXPECT_FLOAT_EQ(g.speedScale, w.speedScale);
                EXPECT_FLOAT_EQ(g.damageScale, w.damageScale);
                EXPECT_FLOAT_EQ(g.radiusScale, w.radiusScale);
                EXPECT_EQ(g.pierce, w.pierce);
                EXPECT_FLOAT_EQ(g.splashRadius, w.splashRadius);
                EXPECT_FLOAT_EQ(g.splashDamageScale, w.splashDamageScale);
                EXPECT_EQ(g.chainCount, w.chainCount);
                EXPECT_FLOAT_EQ(g.chainRange, w.chainRange);
                EXPECT_FLOAT_EQ(g.chainDamageScale, w.chainDamageScale);
                EXPECT_EQ(g.visual, w.visual);
            }
        }
    }

    // Pickup and heat tuning are part of the same shipped data file.
    EXPECT_FLOAT_EQ(config.pickups.dropChance, defaults.pickups.dropChance);
    EXPECT_EQ(config.pickups.maxDropsPerWave, defaults.pickups.maxDropsPerWave);
    EXPECT_FLOAT_EQ(config.pickups.coreChance, defaults.pickups.coreChance);
    EXPECT_FLOAT_EQ(config.pickups.fallSpeed, defaults.pickups.fallSpeed);
    EXPECT_EQ(config.pickups.maxPowerBonus, defaults.pickups.maxPowerBonus);
    EXPECT_EQ(config.pickups.coreScoreBase, defaults.pickups.coreScoreBase);
    EXPECT_EQ(config.pickups.coreScorePerLevel, defaults.pickups.coreScorePerLevel);
    EXPECT_EQ(config.pickups.charityBatch, defaults.pickups.charityBatch);
    EXPECT_EQ(config.pickups.charityPerWave, defaults.pickups.charityPerWave);
    EXPECT_EQ(config.pickups.deathPenaltyHighLoss, defaults.pickups.deathPenaltyHighLoss);
    EXPECT_EQ(config.pickups.rngSeed, defaults.pickups.rngSeed);
    EXPECT_FLOAT_EQ(config.tuning.heatCoolPerSecond, defaults.tuning.heatCoolPerSecond);
    EXPECT_FLOAT_EQ(config.tuning.overheatDuration, defaults.tuning.overheatDuration);
}

TEST(WeaponCatalog, ParsesCustomWeaponNormalisesLevelsAndRejectsBadData) {
    const std::string json = R"({
      "weapons": {
        "maxLevel": 2,
        "starter": "arc_coil",
        "defs": {
          "arc_coil": {
            "damage": 15.0,
            "levels": [
              {"shots": [{"x": 0.0}]},
              {"shots": [{"x": 0.0}, {"x": 0.2, "angle": 10.0, "chain": 2, "chainRange": 4.0}]}
            ]
          }
        }
      }
    })";
    GameplayConfig config;
    std::string error;
    ASSERT_TRUE(GameplayConfig::loadFromJson(json, &config, &error)) << error;

    EXPECT_EQ(config.weapons.starter, WeaponType::ArcCoil);
    EXPECT_EQ(config.weapons.maxLevel, 2);
    const WeaponDef& arc = config.weapons.forType(WeaponType::ArcCoil);
    EXPECT_FLOAT_EQ(arc.baseDamage, 15.0f);
    ASSERT_EQ(arc.levels.size(), 3u);
    EXPECT_EQ(arc.levels[1].shots.size(), 2u);
    EXPECT_FLOAT_EQ(arc.levels[1].shots[1].offsetX, 0.2f);
    EXPECT_FLOAT_EQ(arc.levels[1].shots[1].angleDeg, 10.0f);
    EXPECT_EQ(arc.levels[1].shots[1].chainCount, 2);
    EXPECT_FLOAT_EQ(arc.levels[1].shots[1].chainRange, 4.0f);
    // Level 2 was missing: padded with level 1.
    EXPECT_EQ(arc.levels[2].shots.size(), 2u);
    EXPECT_EQ(arc.levels[2].shots[1].chainCount, 2);
    // Other weapons keep their defaults but are normalised to maxLevel + 1.
    const WeaponDef& pulse = config.weapons.forType(WeaponType::PulseRepeater);
    ASSERT_EQ(pulse.levels.size(), 3u);
    EXPECT_FLOAT_EQ(pulse.baseDamage, 10.0f);

    GameplayConfig rejected;
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"weapons": {"defs": {"plasma_rifle": {}}}})", &rejected, &error));
    EXPECT_FALSE(error.empty());
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"weapons": {"defs": {"arc_coil": {"levels": [{"shots": [{"visual": "laser"}]}]}}}})",
        &rejected, &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"weapons": {"defs": {"arc_coil": {"levels": [{"shots": []}]}}}})", &rejected,
        &error));
    EXPECT_FALSE(GameplayConfig::loadFromJson(
        R"({"weapons": {"starter": "nope"}})", &rejected, &error));
}

// --- Player: weapon, heat, death penalty ---------------------------------------

TEST(Player, EquipUpgradeAndDeathPenaltyRules) {
    const GameplayConfig config = GameplayConfig::defaults();
    const WeaponDef& pulse = config.weapons.forType(WeaponType::PulseRepeater);
    const WeaponDef& prism = config.weapons.forType(WeaponType::PrismLance);

    Player player;
    player.reset(0, config, {0.0f, 0.0f}, 0.0f);
    EXPECT_EQ(player.weapon().type, WeaponType::PulseRepeater);
    EXPECT_EQ(player.weapon().level, 0);
    EXPECT_FLOAT_EQ(player.weapon().damage, 10.0f);
    EXPECT_FLOAT_EQ(player.weapon().fireInterval, 0.16f);
    EXPECT_FLOAT_EQ(player.weapon().projectileSpeed, 26.0f);

    for (int i = 0; i < 10; ++i) {
        EXPECT_TRUE(player.upgradeWeapon(pulse, config.weapons.maxLevel));
    }
    EXPECT_EQ(player.weapon().level, 10);
    EXPECT_FALSE(player.upgradeWeapon(pulse, config.weapons.maxLevel));
    EXPECT_EQ(player.weapon().level, 10);

    player.equipWeapon(prism);
    EXPECT_EQ(player.weapon().type, WeaponType::PrismLance);
    EXPECT_EQ(player.weapon().level, 0);
    EXPECT_FLOAT_EQ(player.weapon().damage, 26.0f);
    EXPECT_FLOAT_EQ(player.weapon().fireInterval, 0.42f);
    EXPECT_FLOAT_EQ(player.weapon().projectileSpeed, 34.0f);

    // Above half power the player loses a flat 3 levels; at or below half the
    // level is halved (floor). The weapon type is always kept.
    const std::array<std::pair<int, int>, 5> cases = {{{10, 7}, {6, 3}, {5, 2}, {4, 2}, {1, 0}}};
    for (const auto& [before, after] : cases) {
        Player victim;
        victim.reset(0, config, {0.0f, 0.0f}, 0.0f);
        victim.equipWeapon(prism);
        for (int i = 0; i < before; ++i) {
            victim.upgradeWeapon(prism, config.weapons.maxLevel);
        }
        victim.applyDeathPenalty(prism, config.weapons.maxLevel,
                                 config.pickups.deathPenaltyHighThreshold,
                                 config.pickups.deathPenaltyHighLoss);
        EXPECT_EQ(victim.weapon().level, after) << "from level " << before;
        EXPECT_EQ(victim.weapon().type, WeaponType::PrismLance);
    }
}

TEST(Player, HeatBuildsOverheatsCoolsAndResets) {
    const GameplayConfig config = GameplayConfig::defaults();
    Player player;
    player.reset(0, config, {0.0f, 0.0f}, 0.0f);
    EXPECT_FLOAT_EQ(player.heat(), 0.0f);
    EXPECT_FALSE(player.isOverheated());

    const float perShot = config.weapons.forType(WeaponType::PulseRepeater).heatPerShot;
    ASSERT_GT(perShot, 0.0f);
    const int shotsToOverheat = static_cast<int>(std::ceil(1.0f / perShot));
    for (int i = 0; i < shotsToOverheat - 1; ++i) {
        EXPECT_FALSE(player.consumeFire());
        EXPECT_FALSE(player.isOverheated());
    }
    EXPECT_NEAR(player.heat(), perShot * static_cast<float>(shotsToOverheat - 1), 1.0e-4f);
    // The shot that fills the bar still fires, then locks the weapon.
    EXPECT_TRUE(player.consumeFire());
    EXPECT_TRUE(player.isOverheated());
    EXPECT_FALSE(player.canFire());
    EXPECT_FLOAT_EQ(player.overheatTimer(), config.tuning.overheatDuration);

    player.tick(config.tuning.overheatDuration - 0.1f);
    EXPECT_TRUE(player.isOverheated());
    EXPECT_FALSE(player.canFire());
    player.tick(0.2f);
    EXPECT_FALSE(player.isOverheated());
    EXPECT_FLOAT_EQ(player.heat(), 0.0f);
    EXPECT_TRUE(player.canFire());

    // Heat cools while not firing.
    Player cooled;
    cooled.reset(0, config, {0.0f, 0.0f}, 0.0f);
    cooled.consumeFire();
    const float afterShot = cooled.heat();
    cooled.tick(0.5f);
    EXPECT_NEAR(cooled.heat(), std::max(0.0f, afterShot - config.tuning.heatCoolPerSecond * 0.5f),
                1.0e-4f);

    // Any pickup reset clears the lockout immediately.
    Player rescued;
    rescued.reset(0, config, {0.0f, 0.0f}, 0.0f);
    for (int i = 0; i < shotsToOverheat; ++i) {
        rescued.consumeFire();
    }
    ASSERT_TRUE(rescued.isOverheated());
    rescued.resetHeat();
    EXPECT_FALSE(rescued.isOverheated());
    EXPECT_FLOAT_EQ(rescued.heat(), 0.0f);
    rescued.tick(0.2f);  // the fire cooldown from the last shot also expires
    EXPECT_TRUE(rescued.canFire());
}

// --- Session: volleys, pickups, drops ------------------------------------------

TEST(GameSession, VolleyFollowsWeaponPowerLevelPattern) {
    const GameplayConfig config = quietConfig();
    GameSession session;
    session.initialize(config, 1);
    session.clearEvents();

    fireOnce(session);
    ASSERT_EQ(session.projectiles().activeCount(), 1u);
    for (const Projectile& shot : session.projectiles().projectiles()) {
        if (!shot.alive) {
            continue;
        }
        EXPECT_EQ(shot.owner, 0);
        EXPECT_EQ(shot.damage, 10);
        EXPECT_FLOAT_EQ(shot.velocity.x, 0.0f);
        EXPECT_GT(shot.velocity.y, 0.0f);
    }

    // Level 3 of the Pulse Repeater fires three pulses with the outer outlets
    // angled 5.5 degrees outward.
    step(session, Inputs{}, 12);  // let the fire cooldown expire
    session.projectiles().clear();
    for (int i = 0; i < 3; ++i) {
        session.player(0).upgradeWeapon(config.weapons.forType(WeaponType::PulseRepeater),
                                        config.weapons.maxLevel);
    }
    ASSERT_EQ(session.player(0).weapon().level, 3);
    fireOnce(session);
    ASSERT_EQ(session.projectiles().activeCount(), 3u);
    float leftVx = 0.0f;
    float rightVx = 0.0f;
    for (const Projectile& shot : session.projectiles().projectiles()) {
        if (!shot.alive) {
            continue;
        }
        EXPECT_EQ(shot.damage, 10);
        if (shot.velocity.x < -1.0f) {
            leftVx = shot.velocity.x;
        }
        if (shot.velocity.x > 1.0f) {
            rightVx = shot.velocity.x;
        }
    }
    EXPECT_LT(leftVx, -1.0f);
    EXPECT_GT(rightVx, 1.0f);
}

TEST(GameSession, StarCoreRaisesPowerResetsHeatAndScores) {
    const GameplayConfig config = quietConfig();
    GameSession session;
    session.initialize(config, 1);
    fireOnce(session);  // leaves some heat in the weapon
    ASSERT_GT(session.player(0).heat(), 0.0f);
    session.clearEvents();

    Pickup core;
    core.type = PickupType::StarCore;
    spawnPickupAtPlayer(session, 0, core);
    step(session, Inputs{}, 1);

    const Player& ship = session.player(0);
    EXPECT_EQ(ship.weapon().type, WeaponType::PulseRepeater);
    EXPECT_EQ(ship.weapon().level, 1);
    EXPECT_FLOAT_EQ(ship.heat(), 0.0f);
    EXPECT_EQ(ship.pickupsCollected(), 1);
    EXPECT_EQ(session.pickups().activeCount(), 0u);
    EXPECT_EQ(session.score(), 500 + 100 * 1);
    EXPECT_EQ(ship.scoreContribution(), 600);

    const GameEvent* collected = findEvent(session, GameEventType::PickupCollected);
    ASSERT_NE(collected, nullptr);
    EXPECT_EQ(collected->value, 600);
    EXPECT_EQ(collected->archetype, static_cast<int>(PickupType::StarCore));
    EXPECT_EQ(collected->playerIndex, 0);
    const GameEvent* upgraded = findEvent(session, GameEventType::PowerUpgraded);
    ASSERT_NE(upgraded, nullptr);
    EXPECT_EQ(upgraded->value, 1);
    EXPECT_EQ(upgraded->archetype, static_cast<int>(WeaponType::PulseRepeater));
    EXPECT_EQ(countEvents(session, GameEventType::MaxPowerReached), 0);
}

TEST(GameSession, BeaconSwitchesWeaponOrUpgradesSameWeapon) {
    const GameplayConfig config = quietConfig();
    GameSession session;
    session.initialize(config, 2);
    session.clearEvents();

    // A Prism Lance beacon switches player 1's weapon at level 0; player 2 is
    // untouched.
    Pickup beacon;
    beacon.type = PickupType::WeaponBeacon;
    beacon.weapon = WeaponType::PrismLance;
    spawnPickupAtPlayer(session, 0, beacon);
    step(session, Inputs{}, 1);

    EXPECT_EQ(session.player(0).weapon().type, WeaponType::PrismLance);
    EXPECT_EQ(session.player(0).weapon().level, 0);
    EXPECT_EQ(session.player(1).weapon().type, WeaponType::PulseRepeater);
    EXPECT_EQ(session.player(1).weapon().level, 0);
    EXPECT_EQ(session.score(), 1200);
    const GameEvent* changed = findEvent(session, GameEventType::WeaponChanged);
    ASSERT_NE(changed, nullptr);
    EXPECT_EQ(changed->value, static_cast<int>(WeaponType::PrismLance));
    EXPECT_EQ(changed->archetype, 0);
    EXPECT_EQ(changed->playerIndex, 0);
    EXPECT_EQ(countEvents(session, GameEventType::PowerUpgraded), 0);
    session.clearEvents();

    // The same beacon again upgrades firepower instead of switching.
    spawnPickupAtPlayer(session, 0, beacon);
    step(session, Inputs{}, 1);
    EXPECT_EQ(session.player(0).weapon().type, WeaponType::PrismLance);
    EXPECT_EQ(session.player(0).weapon().level, 1);
    EXPECT_EQ(countEvents(session, GameEventType::WeaponChanged), 0);
    EXPECT_EQ(countEvents(session, GameEventType::PowerUpgraded), 1);
    EXPECT_EQ(session.score(), 2400);

    // Level 1 Prism Lance fires one lance with 1.2x damage and 1.3x... pierce 1.
    step(session, Inputs{}, 30);
    session.projectiles().clear();
    fireOnce(session);
    ASSERT_EQ(session.projectiles().activeCount(), 1u);
    for (const Projectile& shot : session.projectiles().projectiles()) {
        if (shot.alive) {
            EXPECT_EQ(shot.damage, static_cast<int>(std::lround(26.0f * 1.2f)));
            EXPECT_EQ(shot.pierce, 1);
            EXPECT_EQ(shot.visual, static_cast<int>(ShotVisual::Lance));
        }
    }
}

TEST(GameSession, MaxPowerBonusIsAwardedOncePerPlayer) {
    const GameplayConfig config = quietConfig();
    GameSession session;
    session.initialize(config, 1);
    const WeaponDef& pulse = config.weapons.forType(WeaponType::PulseRepeater);
    for (int i = 0; i < config.weapons.maxLevel; ++i) {
        session.player(0).upgradeWeapon(pulse, config.weapons.maxLevel);
    }
    ASSERT_EQ(session.player(0).weapon().level, 10);
    session.clearEvents();

    Pickup core;
    core.type = PickupType::StarCore;
    spawnPickupAtPlayer(session, 0, core);
    step(session, Inputs{}, 1);
    EXPECT_EQ(session.player(0).weapon().level, 10);
    EXPECT_EQ(session.score(), 500 + 100 * 10 + config.pickups.maxPowerBonus);
    EXPECT_EQ(countEvents(session, GameEventType::MaxPowerReached), 1);
    const GameEvent* maxed = findEvent(session, GameEventType::MaxPowerReached);
    ASSERT_NE(maxed, nullptr);
    EXPECT_EQ(maxed->value, config.pickups.maxPowerBonus);
    EXPECT_EQ(maxed->archetype, static_cast<int>(WeaponType::PulseRepeater));
    session.clearEvents();

    // A second core at max level still scores but never repeats the bonus.
    spawnPickupAtPlayer(session, 0, core);
    step(session, Inputs{}, 1);
    EXPECT_EQ(countEvents(session, GameEventType::MaxPowerReached), 0);
    EXPECT_EQ(session.score(),
              (500 + 100 * 10) * 2 + config.pickups.maxPowerBonus);
}

TEST(GameSession, ReachingMaxLevelWithACoreAwardsFullPower) {
    const GameplayConfig config = quietConfig();
    GameSession session;
    session.initialize(config, 1);
    const WeaponDef& nova = config.weapons.forType(WeaponType::NovaScatter);
    session.player(0).equipWeapon(nova);
    for (int i = 0; i < config.weapons.maxLevel - 1; ++i) {
        session.player(0).upgradeWeapon(nova, config.weapons.maxLevel);
    }
    ASSERT_EQ(session.player(0).weapon().level, 9);
    session.clearEvents();

    Pickup core;
    core.type = PickupType::StarCore;
    spawnPickupAtPlayer(session, 0, core);
    step(session, Inputs{}, 1);
    EXPECT_EQ(session.player(0).weapon().level, 10);
    EXPECT_EQ(countEvents(session, GameEventType::PowerUpgraded), 1);
    EXPECT_EQ(countEvents(session, GameEventType::MaxPowerReached), 1);
}

TEST(GameSession, DeathHalvesFirepowerAndKeepsWeaponPerPlayer) {
    const GameplayConfig config = quietConfig();
    GameSession session;
    session.initialize(config, 2);
    givePower(session, config, 0, WeaponType::ArcCoil, 8);
    givePower(session, config, 1, WeaponType::ArcCoil, 8);
    ASSERT_EQ(session.player(0).weapon().level, 8);

    session.damagePlayer(0, 1000);

    EXPECT_EQ(session.player(0).weapon().type, WeaponType::ArcCoil);
    EXPECT_EQ(session.player(0).weapon().level, 5);  // 8 - 3 (above half power)
    EXPECT_EQ(session.player(1).weapon().type, WeaponType::ArcCoil);
    EXPECT_EQ(session.player(1).weapon().level, 8);  // partner untouched
    EXPECT_EQ(session.lives(), config.rules.sharedLives - 1);

    // At or below half power the level is halved instead.
    GameSession low;
    low.initialize(config, 1);
    givePower(low, config, 0, WeaponType::CinderMortar, 4);
    low.damagePlayer(0, 1000);
    EXPECT_EQ(low.player(0).weapon().type, WeaponType::CinderMortar);
    EXPECT_EQ(low.player(0).weapon().level, 2);
}

TEST(GameSession, ReliefDropsSpawnForUnderpoweredPlayersAndRespectOwnership) {
    GameplayConfig config = quietConfig();
    config.wave.clearDelay = 0.1f;
    config.pickups.charityBatch = 6;
    config.pickups.charityPerWave = 1;
    config.pickups.charityBaseLevel = 0;
    GameSession session;
    session.initialize(config, 2);

    // Wave 1 requires level 0: no relief drop at session start.
    EXPECT_EQ(session.pickups().activeCount(), 0u);

    // Clear the (empty) wave and enter wave 2: requirement is level 1, both
    // players are at level 0, so each receives 6 owner-only Star Cores.
    int frames = 0;
    while (session.wave() < 2 && frames < 120) {
        session.update(kDt, Inputs{});
        ++frames;
    }
    ASSERT_EQ(session.wave(), 2);
    ASSERT_EQ(session.pickups().activeCount(), 12u);
    int owner0 = 0;
    int owner1 = 0;
    for (const Pickup& pickup : session.pickups().pickups()) {
        if (!pickup.alive) {
            continue;
        }
        EXPECT_EQ(pickup.type, PickupType::StarCore);
        EXPECT_TRUE(pickup.fromCharity);
        if (pickup.owner == 0) {
            ++owner0;
        } else if (pickup.owner == 1) {
            ++owner1;
        }
    }
    EXPECT_EQ(owner0, 6);
    EXPECT_EQ(owner1, 6);

    // Owner-restricted pickups are invisible to the other player.
    GameSession owned;
    owned.initialize(quietConfig(), 2);
    Pickup reserved;
    reserved.type = PickupType::StarCore;
    reserved.owner = 1;
    spawnPickupAtPlayer(owned, 0, reserved);
    step(owned, Inputs{}, 1);
    EXPECT_EQ(owned.player(0).weapon().level, 0);
    EXPECT_EQ(owned.pickups().activeCount(), 1u);

    for (Pickup& pickup : owned.pickups().pickups()) {
        if (pickup.alive) {
            pickup.position = owned.player(1).position();
        }
    }
    step(owned, Inputs{}, 1);
    EXPECT_EQ(owned.player(1).weapon().level, 1);
    EXPECT_EQ(owned.player(0).weapon().level, 0);
    EXPECT_EQ(owned.pickups().activeCount(), 0u);
}

TEST(GameSession, DropBudgetLimitsPickupsPerWaveAndCoreComesFirst) {
    GameplayConfig config = quietConfig();
    makeDummyEnemy(config, 10);
    config.pickups.dropChance = 1.0f;
    config.pickups.coreChance = 1.0f;
    config.pickups.swayAmplitude = 0.0f;  // deterministic collection by the stationary ship
    config.pickups.maxDropsPerWave = 2;
    config.wave.clearDelay = 100.0f;
    for (int i = 0; i < 4; ++i) {
        config.wave.formations.push_back(
            singleEnemy(EnemyArchetype::Drone, {-3.5f, -1.0f + static_cast<float>(i)}));
    }
    GameSession session;
    session.initialize(config, 1);
    session.clearEvents();

    Inputs fire{};
    fire[0].fire = true;
    step(session, fire, 600);
    ASSERT_EQ(session.enemiesRemaining(), 0u);

    int collectedCores = 0;
    int collectedBeacons = 0;
    for (const GameEvent& event : session.events()) {
        if (event.type == GameEventType::PickupCollected) {
            if (event.archetype == static_cast<int>(PickupType::StarCore)) {
                ++collectedCores;
            } else {
                ++collectedBeacons;
            }
        }
    }
    const int stillFalling = static_cast<int>(session.pickups().activeCount());
    EXPECT_EQ(collectedCores + collectedBeacons + stillFalling, 2);
    EXPECT_EQ(collectedCores, 1);   // at most one Star Core per wave
    EXPECT_EQ(collectedBeacons, 1); // the second drop fills the budget
}

TEST(GameSession, OverheatLocksWeaponUntilCooldownOrPickup) {
    GameplayConfig config = quietConfig();
    WeaponDef& pulse = config.weapons.forType(WeaponType::PulseRepeater);
    pulse.heatPerShot = 0.55f;
    config.tuning.heatCoolPerSecond = 0.01f;
    config.tuning.overheatDuration = 3.0f;
    GameSession session;
    session.initialize(config, 1);
    session.clearEvents();

    Inputs fire{};
    fire[0].fire = true;
    for (int frame = 0; frame < 20; ++frame) {
        session.update(kDt, fire);
    }
    ASSERT_TRUE(session.player(0).isOverheated());
    EXPECT_FALSE(session.player(0).canFire());
    EXPECT_EQ(session.player(0).shotsFired(), 2);  // two shots filled the bar
    EXPECT_EQ(countEvents(session, GameEventType::PlayerOverheated), 1);

    // Holding fire during the lockout does not fire.
    for (int frame = 0; frame < 60; ++frame) {
        session.update(kDt, fire);
    }
    EXPECT_EQ(session.player(0).shotsFired(), 2);
    EXPECT_TRUE(session.player(0).isOverheated());

    // A Star Core clears the heat and the lockout, so firing resumes.
    Pickup core;
    core.type = PickupType::StarCore;
    spawnPickupAtPlayer(session, 0, core);
    session.update(kDt, Inputs{});
    EXPECT_FALSE(session.player(0).isOverheated());
    EXPECT_FLOAT_EQ(session.player(0).heat(), 0.0f);
    session.update(kDt, fire);
    EXPECT_EQ(session.player(0).shotsFired(), 3);
}

// --- Session: shot traits -------------------------------------------------------

TEST(GameSession, ExplosiveShellSplashesNearbyEnemies) {
    GameplayConfig config = quietConfig();
    makeDummyEnemy(config, 100);
    config.enemies.drone.score = 0;
    FormationSpec line;
    line.time = 0.0f;
    line.archetype = EnemyArchetype::Drone;
    line.shape = FormationShape::Line;
    line.count = 3;
    line.origin = {-3.5f, -1.0f};
    line.spacing = 1.5f;
    line.swayAmplitude = 0.0f;
    line.swayFrequency = 0.0f;
    config.wave.formations.push_back(line);

    GameSession session;
    session.initialize(config, 1);
    session.player(0).equipWeapon(config.weapons.forType(WeaponType::CinderMortar));
    session.clearEvents();
    fireOnce(session);
    step(session, Inputs{}, 40);

    const GameEvent* burst = findEvent(session, GameEventType::ProjectileBurst);
    ASSERT_NE(burst, nullptr);
    EXPECT_EQ(burst->value, 160);  // splash radius 1.6 * 100

    int hits = 0;
    for (const Enemy& enemy : session.enemies().enemies()) {
        if (!enemy.alive) {
            continue;
        }
        ++hits;
        if (std::fabs(enemy.position.x + 3.5f) < 0.01f) {
            EXPECT_EQ(enemy.health, 100 - 18);  // direct hit
        } else {
            EXPECT_EQ(enemy.health, 100 - 11);  // 60% splash
        }
    }
    EXPECT_EQ(hits, 3);
    EXPECT_EQ(session.player(0).damageDealt(), 18 + 11 + 11);
}

TEST(GameSession, PiercingLanceHitsEachEnemyOnce) {
    GameplayConfig config = quietConfig();
    makeDummyEnemy(config, 100);
    config.enemies.drone.score = 0;
    config.wave.formations.push_back(singleEnemy(EnemyArchetype::Drone, {-3.5f, -1.0f}));
    config.wave.formations.push_back(singleEnemy(EnemyArchetype::Drone, {-3.5f, 0.0f}));
    config.wave.formations.push_back(singleEnemy(EnemyArchetype::Drone, {-3.5f, 1.0f}));

    GameSession session;
    session.initialize(config, 1);
    givePower(session, config, 0, WeaponType::PrismLance, 2);  // pierce 2, 1.4x damage
    session.clearEvents();
    fireOnce(session);
    step(session, Inputs{}, 40);

    for (const Enemy& enemy : session.enemies().enemies()) {
        if (!enemy.alive) {
            continue;
        }
        if (enemy.position.y > 0.5f) {
            EXPECT_EQ(enemy.health, 100);  // third enemy is behind the pierce limit
        } else {
            EXPECT_EQ(enemy.health, 100 - 36);  // 26 * 1.4 rounded
        }
    }
    EXPECT_EQ(countEvents(session, GameEventType::EnemyHit), 2);
    EXPECT_EQ(session.player(0).damageDealt(), 72);
}

TEST(GameSession, ArcCoilChainsToNearestEnemy) {
    GameplayConfig config = quietConfig();
    makeDummyEnemy(config, 100);
    config.enemies.drone.score = 0;
    config.wave.formations.push_back(singleEnemy(EnemyArchetype::Drone, {-3.5f, -1.0f}));
    config.wave.formations.push_back(singleEnemy(EnemyArchetype::Drone, {-1.5f, -1.0f}));

    GameSession session;
    session.initialize(config, 1);
    session.player(0).equipWeapon(config.weapons.forType(WeaponType::ArcCoil));
    session.clearEvents();
    fireOnce(session);
    step(session, Inputs{}, 30);

    for (const Enemy& enemy : session.enemies().enemies()) {
        if (!enemy.alive) {
            continue;
        }
        if (enemy.position.x < -3.0f) {
            EXPECT_EQ(enemy.health, 100 - 12);  // direct hit
        } else {
            EXPECT_EQ(enemy.health, 100 - 7);  // 60% chain damage (rounded)
        }
    }
    EXPECT_EQ(countEvents(session, GameEventType::EnemyHit), 2);
    EXPECT_EQ(session.player(0).damageDealt(), 19);
}
