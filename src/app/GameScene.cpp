#include "app/GameScene.h"

#include "app/AssetPaths.h"
#include "app/ProceduralTextures.h"
#include "core/Log.h"
#include "renderer/Renderer.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace cw::app {
namespace {

constexpr const char* kLogCategory = "game";

// Delivered sprite art lives in assets/art/png as 2x canvas rasters (mip
// mapped on upload). Each lookup takes the suffixes it accepts in preference
// order, so an older or partial asset checkout still resolves a fallback.
std::filesystem::path findArt(const std::string& stem,
                              std::initializer_list<const char*> suffixes) {
    for (const char* suffix : suffixes) {
        std::filesystem::path path = findAssetPath("assets/art/png/" + stem + suffix);
        if (!path.empty()) {
            return path;
        }
    }
    return {};
}

// Pickup sprites prefer the 2x canvas raster (256 px) and fall back to the
// original 64 px raster. tools/rasterize_sprites.py regenerates both.
std::filesystem::path findPickupArt(const std::string& stem) {
    return findArt(stem, {"_256.png", "_64.png"});
}

/// Loads a delivered PNG over `target`; returns false (leaving `target`
/// untouched) when the file is missing or fails to decode.
bool loadArtTexture(renderer::Texture& target, const std::string& stem,
                    std::initializer_list<const char*> suffixes, const char* label) {
    const std::filesystem::path path = findArt(stem, suffixes);
    if (path.empty()) {
        return false;
    }
    renderer::Texture art;
    std::string error;
    if (!art.loadFromFile(path, &error)) {
        core::Log::warn(kLogCategory, std::string("sprite art failed to load for ") + label +
                                          " (" + error + "); keeping procedural stand-in");
        return false;
    }
    const std::string summary = std::to_string(art.width()) + "x" + std::to_string(art.height()) +
                                ", " + std::to_string(art.mipLevels()) + " mips";
    target = std::move(art);
    core::Log::info(kLogCategory,
                    "loaded sprite art: " + path.generic_string() + " (" + summary + ")");
    return true;
}

constexpr float kShipSize = 2.0f;
constexpr float kPi = 3.14159265358979f;

// Pseudo-3D orientation of sprites (see transformSpriteCorner3D):
// the player Raptor banks up to ~26 degrees at full lateral speed and tilts
// its nose slightly when climbing/diving; enemies lean into their weave.
constexpr float kPlayerBankMax = 0.52f;    // radians (~30 degrees) at full lateral speed
constexpr float kPlayerPitchMax = 0.10f;   // radians at full vertical speed
constexpr float kBankResponse = 9.0f;      // smoothing rate, 1/s
constexpr float kSpritePerspective = 0.24f;  // near/far scaling strength, 1/world unit
constexpr float kBankYawFactor = 0.20f;      // nose yaw (2D rotation) per radian of bank

struct PlayerVisuals {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
    glm::vec4 trailColor;
    glm::vec4 trailColorEnd;
};

PlayerVisuals visualsFor(int playerIndex) {
    if (playerIndex == 0) {
        return {150, 225, 255, glm::vec4(0.35f, 0.80f, 1.0f, 0.60f),
                glm::vec4(0.15f, 0.30f, 0.85f, 0.0f)};
    }
    return {255, 200, 130, glm::vec4(1.0f, 0.68f, 0.32f, 0.60f),
            glm::vec4(0.85f, 0.25f, 0.15f, 0.0f)};
}

/// Hostile accent colour per archetype (used for explosions, hit flashes and
/// enemy bolts).
std::uint32_t enemyRgb(gameplay::EnemyArchetype archetype) {
    switch (archetype) {
        case gameplay::EnemyArchetype::Drone:
            return renderer::packRgba(255, 118, 88, 255);
        case gameplay::EnemyArchetype::Weaver:
            return renderer::packRgba(110, 255, 188, 255);
        case gameplay::EnemyArchetype::Lancer:
            return renderer::packRgba(214, 140, 255, 255);
        case gameplay::EnemyArchetype::Sentinel:
            return renderer::packRgba(56, 214, 232, 255);
    }
    return renderer::packRgba(255, 255, 255, 255);
}

// Environmental hazard accent per temperature (used for rim light, debris and
// hit flashes): cold rocks are icy blue, ember orange, solar gold.
std::uint32_t hazardRgb(gameplay::HazardTemperature temperature) {
    switch (temperature) {
        case gameplay::HazardTemperature::Ember:
            return renderer::packRgba(255, 132, 74, 255);
        case gameplay::HazardTemperature::Solar:
            return renderer::packRgba(255, 214, 108, 255);
        case gameplay::HazardTemperature::Cold:
        default:
            return renderer::packRgba(168, 214, 255, 255);
    }
}

// Warm albedo tint applied to heated rocks so ember/solar read at a glance
// even before their additive fissure overlay is drawn.
glm::vec3 hazardTint(gameplay::HazardTemperature temperature) {
    switch (temperature) {
        case gameplay::HazardTemperature::Ember:
            return {1.0f, 0.86f, 0.74f};
        case gameplay::HazardTemperature::Solar:
            return {1.0f, 0.76f, 0.58f};
        case gameplay::HazardTemperature::Cold:
        default:
            return {1.0f, 1.0f, 1.0f};
    }
}

const char* hazardStem(int sizeIndex) {
    switch (static_cast<gameplay::HazardSize>(sizeIndex)) {
        case gameplay::HazardSize::Big:
            return "enemy_asteroid_big";
        case gameplay::HazardSize::Small:
            return "enemy_asteroid_small";
        case gameplay::HazardSize::Fragment:
        default:
            return "enemy_asteroid_fragment";
    }
}

const char* hazardHeatStem(int sizeIndex) {
    switch (static_cast<gameplay::HazardSize>(sizeIndex)) {
        case gameplay::HazardSize::Big:
            return "fx_asteroid_heat_big";
        case gameplay::HazardSize::Small:
            return "fx_asteroid_heat_small";
        case gameplay::HazardSize::Fragment:
        default:
            return "fx_asteroid_heat_fragment";
    }
}

// Delivered enemy art fills ~89-92% of its canvas (vs ~70% for the procedural
// shapes), so the art path trims the quad by ~10% to keep the same on-screen mass.
float enemyDrawSize(gameplay::EnemyArchetype archetype, bool art) {
    if (art) {
        switch (archetype) {
            case gameplay::EnemyArchetype::Drone:
                return 1.30f;
            case gameplay::EnemyArchetype::Weaver:
                return 1.55f;
            case gameplay::EnemyArchetype::Lancer:
                return 2.00f;
            case gameplay::EnemyArchetype::Sentinel:
                return 1.80f;  // drawn by drawSentinels; kept for completeness
        }
    }
    switch (archetype) {
        case gameplay::EnemyArchetype::Drone:
            return 1.45f;
        case gameplay::EnemyArchetype::Weaver:
            return 1.75f;
        case gameplay::EnemyArchetype::Lancer:
            return 2.25f;
        case gameplay::EnemyArchetype::Sentinel:
            return 1.80f;
    }
    return 1.5f;
}

// Hinge pivots of the derived enemy layers, in the 512x512 authored canvas
// (pixels, y down). They mirror PIVOTS in tools/derive_enemy_layers.py: the
// wing pivots sit on the wing-root edge of the port wing group, the neck
// pivots under the jaw/wattles so the head rocks like a bobblehead.
constexpr float kEnemyCanvas = 512.0f;
constexpr glm::vec2 kDroneWingPivot{186.0f, 255.0f};
constexpr glm::vec2 kWeaverWingPivot{209.0f, 260.0f};
constexpr glm::vec2 kDroneNeckPivot{256.0f, 340.0f};
constexpr glm::vec2 kWeaverNeckPivot{256.0f, 335.0f};
constexpr glm::vec2 kLancerNeckPivot{256.0f, 330.0f};

// Builds the draw for one layer of an enemy sprite. `body` carries the shared
// canvas transform (centre, square size, hull rotation, FX); the layer keeps
// that transform but hinges around `pivotPx` by `angle` radians (CCW). With
// `mirror` the layer is flipped across the canvas centre line - the port wing
// art doubles as the starboard wing - and the hinge is mirrored with it
// (negative width + negated rotation). Because the quad is rotated around the
// pivot rather than its own centre, the layer's centre is offset by
// R(bodyRot) * (q - R(a) * q), where q is the pivot in the (mirrored) sprite's
// local frame and a = mirror ? -angle : angle.
renderer::SpriteDraw hingeLayer(const renderer::SpriteDraw& body, glm::vec2 pivotPx,
                                float angle, bool mirror) {
    const float size = body.size.x;
    const glm::vec2 local{(pivotPx.x - kEnemyCanvas * 0.5f) / kEnemyCanvas * size,
                          -(pivotPx.y - kEnemyCanvas * 0.5f) / kEnemyCanvas * size};
    const float sign = mirror ? -1.0f : 1.0f;
    const glm::vec2 q{sign * local.x, local.y};
    const float a = sign * angle;
    const float ca = std::cos(a);
    const float sa = std::sin(a);
    const glm::vec2 hinge{q.x - (q.x * ca - q.y * sa), q.y - (q.x * sa + q.y * ca)};
    const float cb = std::cos(body.rotation);
    const float sb = std::sin(body.rotation);
    renderer::SpriteDraw layer = body;
    layer.size.x = sign * size;
    layer.rotation = body.rotation + a;
    layer.position =
        body.position +
        glm::vec2(hinge.x * cb - hinge.y * sb, hinge.x * sb + hinge.y * cb);
    // Layers share the body centre as the pivot of the pseudo-3D transform so
    // the whole canvas banks as one rigid sprite.
    layer.pivotOffset = body.position - layer.position;
    return layer;
}

// Delivered enemy egg art per archetype (orange / green / purple family).
const char* enemyEggStem(int archetypeIndex) {
    switch (static_cast<gameplay::EnemyArchetype>(archetypeIndex)) {
        case gameplay::EnemyArchetype::Drone:
            return "projectile_egg_orange";
        case gameplay::EnemyArchetype::Weaver:
            return "projectile_egg_green";
        case gameplay::EnemyArchetype::Lancer:
            return "projectile_egg_purple";
        case gameplay::EnemyArchetype::Sentinel:
            return "bolt_sentinel";
    }
    return "projectile_egg_orange";
}

std::uint32_t rgbFrom(const std::array<std::uint8_t, 3>& c, std::uint8_t alpha = 255) {
    return renderer::packRgba(c[0], c[1], c[2], alpha);
}

}  // namespace

GameScene::~GameScene() {
    shutdown();
}

bool GameScene::initialize(const renderer::ShaderHandles& shaders, const gameplay::GameplayConfig& config,
                           int playerCount, localization::Localization* localization,
                           audio::AudioMixer* audio, std::string* errorOut, int startWave) {
    if (ready_) {
        return true;
    }
    shutdown();
    (void)shaders;
    localization_ = localization;
    audio_ = audio;

    if (!background_.initialize(errorOut)) {
        return false;
    }
    if (!batch_.initialize(4096, errorOut)) {
        background_.shutdown();
        return false;
    }
    if (!particles_.initialize(4096, 0x6A3E5C0u, errorOut)) {
        batch_.shutdown();
        background_.shutdown();
        return false;
    }
    if (!createTextures(errorOut)) {
        shutdown();
        return false;
    }
    shipMeshReady_ = loadShipModel();
    // Three-layer parallax background (far / mid / near); when any layer is
    // missing the procedural starfield stays active.
    {
        const std::array<std::filesystem::path, 3> layers = {
            findAssetPath("assets/art/png/bg_space_far_2048x1152.png"),
            findAssetPath("assets/art/png/bg_space_mid_2048x1152.png"),
            findAssetPath("assets/art/png/bg_space_near_2048x1152.png"),
        };
        std::string bgError;
        if (layers[0].empty() || layers[1].empty() || layers[2].empty()) {
            core::Log::warn(kLogCategory,
                            "parallax background art missing; using procedural starfield");
        } else if (!background_.loadParallaxLayers(layers, &bgError)) {
            core::Log::warn(kLogCategory, "parallax background unavailable (" + bgError +
                                              "); using procedural starfield");
        } else {
            core::Log::info(kLogCategory, "parallax background active (3 layers)");
        }
    }

    // Text is optional: when fonts or the shaping stack are unavailable the
    // scene still runs, only without HUD text. The pixel sizes are design
    // sizes at the 1080p reference density; TextRenderer re-rasterizes the
    // glyph atlas for the actual scene-target density (TD-026).
    const std::vector<std::filesystem::path> fonts = defaultFontFiles();
    if (fonts.empty()) {
        core::Log::warn(kLogCategory, "no font files found; HUD text disabled");
    } else {
        std::string textError;
        if (!hudText_.initialize(fonts, 26.0f, &textError)) {
            core::Log::warn(kLogCategory, "HUD text renderer unavailable: " + textError);
        }
        if (!titleText_.initialize(fonts, 54.0f, &textError)) {
            core::Log::warn(kLogCategory, "title text renderer unavailable: " + textError);
        }
    }

    session_.initialize(config, playerCount, startWave);
    fx_ = {};
    banners_ = {};
    bannerCount_ = 0;
    lastEncounterKind_ = gameplay::EncounterKind::None;
    lastSharedBeacons_ = 0;
    lastSharedCores_ = 0;
    ready_ = true;
    core::Log::info(kLogCategory, "game scene ready (" + std::to_string(session_.playerCount()) +
                                      " player(s), " + std::to_string(session_.lives()) +
                                      " shared lives, wave " + std::to_string(session_.wave()) +
                                      ", encounter " +
                                      std::string(gameplay::encounterKindName(
                                          session_.encounterKind())) +
                                      ")");
    return true;
}

bool GameScene::createTextures(std::string* errorOut) {
    constexpr int kEnemySize = 96;
    const std::vector<std::uint8_t> drone =
        makeEnemyTexture(EnemyShape::Drone, kEnemySize, kEnemySize);
    if (!enemyDroneTexture_.createRGBA8(kEnemySize, kEnemySize, drone.data(), errorOut)) {
        return false;
    }
    const std::vector<std::uint8_t> weaver =
        makeEnemyTexture(EnemyShape::Weaver, kEnemySize, kEnemySize);
    if (!enemyWeaverTexture_.createRGBA8(kEnemySize, kEnemySize, weaver.data(), errorOut)) {
        return false;
    }
    const std::vector<std::uint8_t> lancer =
        makeEnemyTexture(EnemyShape::Lancer, kEnemySize, kEnemySize);
    if (!enemyLancerTexture_.createRGBA8(kEnemySize, kEnemySize, lancer.data(), errorOut)) {
        return false;
    }
    constexpr int kGlowSize = 64;
    const std::vector<std::uint8_t> glow = makeGlowTexture(kGlowSize);
    if (!glowTexture_.createRGBA8(kGlowSize, kGlowSize, glow.data(), errorOut)) {
        return false;
    }
    const std::uint8_t markerPixel[4] = {255, 255, 255, 255};
    if (!markerTexture_.createRGBA8(1, 1, markerPixel, errorOut)) {
        return false;
    }
    constexpr int kPickupSize = 64;
    const std::vector<std::uint8_t> core = makePickupTexture(PickupShape::StarCore, kPickupSize);
    if (!pickupCoreTexture_.createRGBA8(kPickupSize, kPickupSize, core.data(), errorOut)) {
        return false;
    }
    // Final art wins over the procedural stand-in when the raster is present;
    // a missing or broken PNG simply keeps the stand-in (partial art set safe).
    pickupCoreArt_ = false;
    const std::filesystem::path coreArt = findPickupArt("pickup_star_core");
    if (!coreArt.empty()) {
        renderer::Texture artTexture;
        std::string artError;
        if (artTexture.loadFromFile(coreArt, &artError)) {
            const std::string summary =
                std::to_string(artTexture.width()) + "x" + std::to_string(artTexture.height()) +
                ", " + std::to_string(artTexture.mipLevels()) + " mips";
            pickupCoreTexture_ = std::move(artTexture);
            pickupCoreArt_ = true;
            core::Log::info(kLogCategory,
                            "loaded sprite art: " + coreArt.generic_string() + " (" + summary + ")");
        } else {
            core::Log::warn(kLogCategory, "sprite art failed to load (" + artError +
                                              "); keeping procedural star core");
        }
    }
    const std::vector<std::uint8_t> box = makePickupTexture(PickupShape::BeaconBox, kPickupSize);
    if (!pickupBeaconTexture_.createRGBA8(kPickupSize, kPickupSize, box.data(), errorOut)) {
        return false;
    }
    const std::vector<std::uint8_t> ribbon =
        makePickupTexture(PickupShape::BeaconRibbon, kPickupSize);
    if (!pickupRibbonTexture_.createRGBA8(kPickupSize, kPickupSize, ribbon.data(), errorOut)) {
        return false;
    }
    // One final-art texture per weapon; a missing or broken PNG keeps that
    // weapon's procedural crate + ribbon stand-in.
    pickupBeaconArt_.fill(false);
    for (int w = 0; w < gameplay::kWeaponCount; ++w) {
        const auto type = static_cast<gameplay::WeaponType>(w);
        const std::string stem =
            std::string("pickup_beacon_") + gameplay::weaponId(type);
        const std::filesystem::path art = findPickupArt(stem);
        if (art.empty()) {
            continue;
        }
        renderer::Texture artTexture;
        std::string artError;
        if (artTexture.loadFromFile(art, &artError)) {
            const std::string summary =
                std::to_string(artTexture.width()) + "x" + std::to_string(artTexture.height()) +
                ", " + std::to_string(artTexture.mipLevels()) + " mips";
            pickupBeaconTextures_[static_cast<std::size_t>(w)] = std::move(artTexture);
            pickupBeaconArt_[static_cast<std::size_t>(w)] = true;
            core::Log::info(kLogCategory,
                            "loaded sprite art: " + art.generic_string() + " (" + summary + ")");
        } else {
            core::Log::warn(kLogCategory, "sprite art failed to load (" + artError +
                                              "); keeping procedural beacon for " +
                                              gameplay::weaponId(type));
        }
    }
    // Enemies: delivered chicken-trooper art per archetype.
    enemyArt_.fill(false);
    enemyArt_[0] = loadArtTexture(enemyDroneTexture_, "enemy_drone", {"_1024.png"}, "drone");
    enemyArt_[1] = loadArtTexture(enemyWeaverTexture_, "enemy_weaver", {"_1024.png"}, "weaver");
    enemyArt_[2] = loadArtTexture(enemyLancerTexture_, "enemy_lancer", {"_1024.png"}, "lancer");
    enemyLampArt_.fill(false);
    enemyLampArt_[0] =
        loadArtTexture(enemyLampTextures_[0], "enemy_drone", {"_lamps_512.png"}, "drone lamps");
    enemyLampArt_[1] =
        loadArtTexture(enemyLampTextures_[1], "enemy_weaver", {"_lamps_512.png"}, "weaver lamps");
    enemyLampArt_[2] =
        loadArtTexture(enemyLampTextures_[2], "enemy_lancer", {"_lamps_512.png"}, "lancer lamps");

    // Derived animation layers (wing/head splits of the same SVGs). Any layer
    // that is missing simply leaves the archetype on the whole-sprite path.
    {
        EnemyLayers& drone = enemyLayers_[0];
        drone.hasBase = loadArtTexture(drone.base, "enemy_drone_base", {"_1024.png"}, "drone base");
        drone.hasWing = loadArtTexture(drone.wing, "enemy_drone_wing", {"_1024.png"}, "drone wing");
        drone.hasOver = loadArtTexture(drone.over, "enemy_drone_over", {"_1024.png"}, "drone over");
        drone.hasHead = loadArtTexture(drone.head, "enemy_drone_head", {"_1024.png"}, "drone head");
        drone.hasBaseLamp = loadArtTexture(drone.baseLamp, "enemy_drone_base", {"_lamps_512.png"},
                                           "drone base lamps");
        drone.hasWingLamp = loadArtTexture(drone.wingLamp, "enemy_drone_wing", {"_lamps_512.png"},
                                           "drone wing lamps");
        drone.hasOverLamp = loadArtTexture(drone.overLamp, "enemy_drone_over", {"_lamps_512.png"},
                                           "drone over lamps");
        drone.hasHeadLamp = loadArtTexture(drone.headLamp, "enemy_drone_head", {"_lamps_512.png"},
                                           "drone head lamps");
        EnemyLayers& weaver = enemyLayers_[1];
        weaver.hasBase =
            loadArtTexture(weaver.base, "enemy_weaver_base", {"_1024.png"}, "weaver base");
        weaver.hasWing =
            loadArtTexture(weaver.wing, "enemy_weaver_wing", {"_1024.png"}, "weaver wing");
        weaver.hasOver =
            loadArtTexture(weaver.over, "enemy_weaver_over", {"_1024.png"}, "weaver over");
        weaver.hasHead =
            loadArtTexture(weaver.head, "enemy_weaver_head", {"_1024.png"}, "weaver head");
        weaver.hasBaseLamp = loadArtTexture(weaver.baseLamp, "enemy_weaver_base",
                                            {"_lamps_512.png"}, "weaver base lamps");
        weaver.hasWingLamp = loadArtTexture(weaver.wingLamp, "enemy_weaver_wing",
                                            {"_lamps_512.png"}, "weaver wing lamps");
        weaver.hasOverLamp = loadArtTexture(weaver.overLamp, "enemy_weaver_over",
                                            {"_lamps_512.png"}, "weaver over lamps");
        weaver.hasHeadLamp = loadArtTexture(weaver.headLamp, "enemy_weaver_head",
                                            {"_lamps_512.png"}, "weaver head lamps");
        EnemyLayers& lancer = enemyLayers_[2];
        lancer.hasBase =
            loadArtTexture(lancer.base, "enemy_lancer_base", {"_1024.png"}, "lancer base");
        lancer.hasHead =
            loadArtTexture(lancer.head, "enemy_lancer_head", {"_1024.png"}, "lancer head");
        lancer.hasBaseLamp = loadArtTexture(lancer.baseLamp, "enemy_lancer_base",
                                            {"_lamps_512.png"}, "lancer base lamps");
        lancer.hasHeadLamp = loadArtTexture(lancer.headLamp, "enemy_lancer_head",
                                            {"_lamps_512.png"}, "lancer head lamps");
    }

    // Player bolts (drawn additively) and enemy eggs per archetype.
    playerBoltArt_.fill(false);
    playerBoltArt_[0] = loadArtTexture(playerBoltTextures_[0], "player_bolt_cyan", {"_128.png"},
                                       "cyan bolt");
    playerBoltArt_[1] = loadArtTexture(playerBoltTextures_[1], "player_bolt_amber", {"_128.png"},
                                       "amber bolt");
    enemyEggArt_.fill(false);
    for (int a = 0; a < gameplay::kEnemyArchetypeCount; ++a) {
        const bool sentinelBolt = a == static_cast<int>(gameplay::EnemyArchetype::Sentinel);
        enemyEggArt_[static_cast<std::size_t>(a)] =
            sentinelBolt
                ? loadArtTexture(enemyEggTextures_[static_cast<std::size_t>(a)], enemyEggStem(a),
                                 {"_128.png"}, "sentinel bolt")
                : loadArtTexture(enemyEggTextures_[static_cast<std::size_t>(a)], enemyEggStem(a),
                                 {"_256.png"}, "enemy egg");
    }
    // Environmental hazards: delivered asteroid sprites per size plus their
    // heat fissure overlays. A missing rock simply draws nothing for that size.
    hazardArt_.fill(false);
    hazardHeatArt_.fill(false);
    for (int s = 0; s < gameplay::kHazardSizeCount; ++s) {
        const std::size_t index = static_cast<std::size_t>(s);
        hazardArt_[index] =
            loadArtTexture(hazardTextures_[index], hazardStem(s), {"_1024.png"}, "asteroid");
        hazardHeatArt_[index] = loadArtTexture(hazardHeatTextures_[index], hazardHeatStem(s),
                                               {"_1024.png"}, "asteroid heat");
    }
    // Bonus courier (Orivyn Relay): skiff, cargo cradle overlay, hull
    // separation halves and the pink courier bolt.
    courierArt_ = loadArtTexture(courierTexture_, "enemy_courier", {"_1024.png"}, "courier");
    courierCradleArt_ = loadArtTexture(courierCradleTexture_, "fx_courier_cradle", {"_1024.png"},
                                       "courier cradle");
    courierHullLeftArt_ = loadArtTexture(courierHullLeftTexture_, "fx_courier_hull_left",
                                         {"_1024.png"}, "courier hull left");
    courierHullRightArt_ = loadArtTexture(courierHullRightTexture_, "fx_courier_hull_right",
                                          {"_1024.png"}, "courier hull right");
    courierBoltArt_ =
        loadArtTexture(courierBoltTexture_, "bolt_courier", {"_128.png"}, "courier bolt");
    // Keldrax Sentry: base hull, independently rotating armour overlay, the
    // exposed-core overlay shown while venting, and its cyan bolt.
    sentinelArt_ =
        loadArtTexture(sentinelTexture_, "enemy_sentinel", {"_1024.png"}, "sentinel");
    sentinelArmorArt_ = loadArtTexture(sentinelArmorTexture_, "enemy_sentinel_armor",
                                       {"_1024.png"}, "sentinel armor");
    sentinelExposedArt_ = loadArtTexture(sentinelExposedTexture_, "fx_sentinel_exposed",
                                         {"_1024.png"}, "sentinel exposed core");
    sentinelBoltArt_ =
        loadArtTexture(sentinelBoltTexture_, "bolt_sentinel", {"_128.png"}, "sentinel bolt");
    return true;
}

bool GameScene::loadShipModel() {
    const std::filesystem::path path = findAssetPath("assets/models/player_raptor.glb");
    if (path.empty()) {
        core::Log::warn(kLogCategory,
                        "player ship model assets/models/player_raptor.glb not found; the ship cannot be drawn");
        return false;
    }
    std::string error;
    if (!shipModel_.loadFromFile(path, &error)) {
        core::Log::warn(kLogCategory, "player ship model failed to load (" + error + ")");
        return false;
    }
    if (!shipMeshRenderer_.initialize(shipModel_, &error)) {
        core::Log::warn(kLogCategory, "player ship model upload failed (" + error + ")");
        shipModel_.clear();
        return false;
    }
    const std::uint8_t white[4] = {255, 255, 255, 255};
    if (!shipWhiteTexture_.createRGBA8(1, 1, white, &error)) {
        core::Log::warn(kLogCategory, "player ship white texture failed (" + error + ")");
        shipMeshRenderer_.shutdown();
        shipModel_.clear();
        return false;
    }
    std::size_t triangles = 0;
    for (const assets::Mesh& mesh : shipModel_.meshes()) {
        triangles += mesh.indices.size() / 3;
    }
    core::Log::info(kLogCategory, "player ship 3D model loaded: " + path.generic_string() + " (" +
                                      std::to_string(shipModel_.meshes().size()) + " primitives, " +
                                      std::to_string(triangles) + " triangles)");
    return true;
}

void GameScene::shutdown() noexcept {
    shipMeshRenderer_.shutdown();
    shipModel_.clear();
    shipWhiteTexture_.destroy();
    shipMeshReady_ = false;
    for (renderer::Texture& texture : enemyLampTextures_) {
        texture.destroy();
    }
    enemyLampArt_.fill(false);
    titleText_.shutdown();
    hudText_.shutdown();
    glowTexture_.destroy();
    markerTexture_.destroy();
    for (renderer::Texture& texture : enemyEggTextures_) {
        texture.destroy();
    }
    for (renderer::Texture& texture : playerBoltTextures_) {
        texture.destroy();
    }
    enemyArt_.fill(false);
    playerBoltArt_.fill(false);
    enemyEggArt_.fill(false);
    for (renderer::Texture& texture : hazardTextures_) {
        texture.destroy();
    }
    for (renderer::Texture& texture : hazardHeatTextures_) {
        texture.destroy();
    }
    hazardArt_.fill(false);
    hazardHeatArt_.fill(false);
    courierTexture_.destroy();
    courierCradleTexture_.destroy();
    courierHullLeftTexture_.destroy();
    courierHullRightTexture_.destroy();
    courierBoltTexture_.destroy();
    courierArt_ = false;
    courierCradleArt_ = false;
    courierHullLeftArt_ = false;
    courierHullRightArt_ = false;
    courierBoltArt_ = false;
    sentinelTexture_.destroy();
    sentinelArmorTexture_.destroy();
    sentinelExposedTexture_.destroy();
    sentinelBoltTexture_.destroy();
    sentinelArt_ = false;
    sentinelArmorArt_ = false;
    sentinelExposedArt_ = false;
    sentinelBoltArt_ = false;
    banners_ = {};
    bannerCount_ = 0;
    lastEncounterKind_ = gameplay::EncounterKind::None;
    lastSharedBeacons_ = 0;
    lastSharedCores_ = 0;
    for (renderer::Texture& texture : pickupBeaconTextures_) {
        texture.destroy();
    }
    pickupRibbonTexture_.destroy();
    pickupBeaconTexture_.destroy();
    pickupCoreTexture_.destroy();
    enemyLancerTexture_.destroy();
    enemyWeaverTexture_.destroy();
    enemyDroneTexture_.destroy();
    for (EnemyLayers& layers : enemyLayers_) {
        layers.base.destroy();
        layers.wing.destroy();
        layers.over.destroy();
        layers.head.destroy();
        layers.hasBase = layers.hasWing = layers.hasOver = layers.hasHead = false;
        layers.baseLamp.destroy();
        layers.wingLamp.destroy();
        layers.overLamp.destroy();
        layers.headLamp.destroy();
        layers.hasBaseLamp = layers.hasWingLamp = layers.hasOverLamp = layers.hasHeadLamp = false;
    }
    particles_.shutdown();
    batch_.shutdown();
    background_.shutdown();
    localization_ = nullptr;
    audio_ = nullptr;
    fx_ = {};
    ready_ = false;
}

void GameScene::update(float dt,
                       const std::array<input::PlayerInput, input::InputRouter::kMaxPlayers>& inputs,
                       float timeSeconds) {
    (void)timeSeconds;
    if (!ready_) {
        return;
    }
    session_.update(dt, inputs);

    // Smooth the ships' pseudo-3D orientation toward their velocity: strafing
    // left/right rolls the hull, climbing/diving tilts the nose.
    for (int index = 0; index < session_.playerCount(); ++index) {
        const gameplay::Player& player = session_.player(index);
        PlayerFx& playerFx = fx_[static_cast<std::size_t>(index)];
        if (!player.isAlive()) {
            playerFx.bank = 0.0f;
            playerFx.pitch = 0.0f;
            continue;
        }
        const float speed = std::max(0.001f, session_.config().tuning.playerSpeed);
        const float targetBank =
            std::clamp(player.velocity().x / speed, -1.0f, 1.0f) * kPlayerBankMax;
        const float targetPitch =
            std::clamp(player.velocity().y / speed, -1.0f, 1.0f) * kPlayerPitchMax;
        const float blend = 1.0f - std::exp(-std::max(0.0f, dt) * kBankResponse);
        playerFx.bank += (targetBank - playerFx.bank) * blend;
        playerFx.pitch += (targetPitch - playerFx.pitch) * blend;
    }

    processSessionEvents();
    session_.clearEvents();
    updateEncounterPresentation(dt);
    emitEffects(dt);
    particles_.update(dt);
}

void GameScene::pushBanner(const char* key, std::uint32_t rgb, float seconds, bool small) {
    if (key == nullptr || seconds <= 0.0f) {
        return;
    }
    if (bannerCount_ >= kMaxBanners) {
        // Drop the oldest banner so the newest announcement is never lost.
        for (int i = 1; i < bannerCount_; ++i) {
            banners_[static_cast<std::size_t>(i - 1)] = banners_[static_cast<std::size_t>(i)];
        }
        bannerCount_ = kMaxBanners - 1;
    }
    Banner& banner = banners_[static_cast<std::size_t>(bannerCount_++)];
    banner.key = key;
    banner.rgb = rgb;
    banner.duration = seconds;
    banner.remaining = seconds;
    banner.small = small;
}

void GameScene::updateEncounterPresentation(float dt) {
    // Advance the banner/toast queue.
    while (bannerCount_ > 0) {
        banners_[0].remaining -= dt;
        if (banners_[0].remaining > 0.0f) {
            break;
        }
        for (int i = 1; i < bannerCount_; ++i) {
            banners_[static_cast<std::size_t>(i - 1)] = banners_[static_cast<std::size_t>(i)];
        }
        --bannerCount_;
    }

    const gameplay::EncounterKind kind = session_.encounterKind();
    const bool supplyActive =
        kind == gameplay::EncounterKind::SupplyRun && session_.encounterActive();
    // Drift Cache start: announce once when the supply interval begins.
    if (supplyActive && lastEncounterKind_ != gameplay::EncounterKind::SupplyRun) {
        if (audio_ != nullptr) {
            audio_->play(audio::SoundEffect::CourierEnter, 0.55f);
        }
        pushBanner("BANNER_SUPPLY_INCOMING", renderer::packRgba(150, 230, 255, 255), 1.5f,
                   false);
        pushBanner("BANNER_SUPPLY_COLLECT", renderer::packRgba(235, 245, 255, 255), 1.9f, false);
    }
    lastEncounterKind_ = kind;

    // Shared pickups (owner -1, not relief drops) are the Drift Cache deliveries
    // and the courier rewards; each new one raises a small contextual toast.
    int sharedBeacons = 0;
    int sharedCores = 0;
    for (const gameplay::Pickup& pickup : session_.pickups().pickups()) {
        if (!pickup.alive || pickup.owner >= 0 || pickup.fromCharity) {
            continue;
        }
        if (pickup.type == gameplay::PickupType::WeaponBeacon) {
            ++sharedBeacons;
        } else {
            ++sharedCores;
        }
    }
    if (supplyActive) {
        if (sharedBeacons > lastSharedBeacons_ || sharedCores > lastSharedCores_) {
            pushBanner("TOAST_SUPPLY_RELEASED", renderer::packRgba(190, 235, 255, 255), 1.25f,
                       true);
        }
    } else {
        if (sharedBeacons > lastSharedBeacons_) {
            pushBanner("TOAST_COURIER_BEACON_RELEASED", renderer::packRgba(255, 226, 176, 255),
                       1.35f, true);
        }
        if (sharedCores > lastSharedCores_) {
            pushBanner("TOAST_FIELD_CORE_RELEASED", renderer::packRgba(150, 230, 255, 255), 1.35f,
                       true);
        }
    }
    lastSharedBeacons_ = sharedBeacons;
    lastSharedCores_ = sharedCores;
}

void GameScene::emitBurst(const glm::vec2& position, std::uint32_t rgb, int count, float speedMax,
                          float size, float lifetime) {
    renderer::ParticleSpawnParams params;
    params.position = position;
    params.depth = 0.04f;
    params.lifetimeMin = lifetime * 0.5f;
    params.lifetimeMax = lifetime;
    params.speedMin = speedMax * 0.3f;
    params.speedMax = speedMax;
    params.directionRad = 0.0f;
    params.spreadRad = 2.0f * kPi;
    params.sizeStart = size;
    params.sizeEnd = 0.05f;
    const float r = static_cast<float>((rgb >> 0) & 0xFFu) / 255.0f;
    const float g = static_cast<float>((rgb >> 8) & 0xFFu) / 255.0f;
    const float b = static_cast<float>((rgb >> 16) & 0xFFu) / 255.0f;
    params.colorStart = glm::vec4(r, g, b, 0.9f);
    params.colorEnd = glm::vec4(r * 0.45f, g * 0.35f, b * 0.35f, 0.0f);
    particles_.emit(params, static_cast<std::uint32_t>(std::max(0, count)));
}

void GameScene::processSessionEvents() {
    for (const gameplay::GameEvent& event : session_.events()) {
        switch (event.type) {
            case gameplay::GameEventType::PlayerShot:
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::PlayerShot, 0.5f);
                }
                break;

            case gameplay::GameEventType::EnemyShot:
                if (audio_ != nullptr) {
                const bool courierBolt =
                    event.archetype == static_cast<int>(gameplay::kCourierShotArchetype);
                    const bool sentinelBolt =
                    event.archetype == static_cast<int>(gameplay::EnemyArchetype::Sentinel);
                    audio_->play(courierBolt   ? audio::SoundEffect::CourierShot
                                 : sentinelBolt ? audio::SoundEffect::SentinelBurst
                                                : audio::SoundEffect::EnemyShot,
                                 courierBolt || sentinelBolt ? 0.5f : 0.4f);
                }
                break;

            case gameplay::GameEventType::EnemyHit:
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::EnemyHit, 0.5f);
                }
                emitBurst(event.position, 0xFFFFFFFFu, 5, 3.0f, 0.45f, 0.2f);
                break;

            case gameplay::GameEventType::EnemyDestroyed: {
                const auto archetype = static_cast<gameplay::EnemyArchetype>(event.archetype);
                const bool sentinel =
                    archetype == gameplay::EnemyArchetype::Sentinel;
                if (audio_ != nullptr) {
                    audio_->play(sentinel ? audio::SoundEffect::SentinelDestroyed
                                          : audio::SoundEffect::EnemyDestroyed,
                                 archetype == gameplay::EnemyArchetype::Lancer ? 0.8f : 0.65f);
                }
                const int count = sentinel ? 42
                                  : archetype == gameplay::EnemyArchetype::Lancer ? 40 : 24;
                emitBurst(event.position, enemyRgb(archetype), count, 7.0f,
                          archetype == gameplay::EnemyArchetype::Lancer ? 1.2f : 0.9f, 0.55f);
                break;
            }

            case gameplay::GameEventType::PlayerHit:
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::PlayerHit, 0.7f);
                }
                emitBurst(event.position, 0xFF88AAFFu, 12, 4.5f, 0.8f, 0.35f);
                break;

            case gameplay::GameEventType::PlayerDestroyed: {
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::PlayerDestroyed, 0.85f);
                }
                const PlayerVisuals visuals = visualsFor(event.playerIndex);
                const std::uint32_t rgb = renderer::packRgba(visuals.r, visuals.g, visuals.b, 255);
                emitBurst(event.position, rgb, 46, 9.0f, 1.3f, 0.75f);
                break;
            }

            case gameplay::GameEventType::WaveStarted:
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::WaveStart, 0.6f);
                }
                break;

            case gameplay::GameEventType::WaveCompleted:
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::WaveClear, 0.7f);
                }
                break;

            case gameplay::GameEventType::GameOver:
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::GameOver, 0.8f);
                }
                break;

            case gameplay::GameEventType::PickupCollected: {
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::Pickup, 0.7f);
                }
                const auto kind = static_cast<gameplay::PickupType>(event.archetype);
                const std::uint32_t rgb = kind == gameplay::PickupType::StarCore
                                              ? renderer::packRgba(150, 225, 255, 255)
                                              : renderer::packRgba(255, 240, 200, 255);
                emitBurst(event.position, rgb, 14, 4.5f, 0.7f, 0.35f);
                break;
            }

            case gameplay::GameEventType::WeaponChanged: {
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::Pickup, 0.85f);
                }
                const auto type = static_cast<gameplay::WeaponType>(event.value);
                const gameplay::WeaponDef& def = session_.config().weapons.forType(type);
                emitBurst(event.position, rgbFrom(def.accent), 26, 6.5f, 0.95f, 0.5f);
                break;
            }

            case gameplay::GameEventType::PowerUpgraded: {
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::Pickup, 0.55f);
                }
                const auto type = static_cast<gameplay::WeaponType>(event.archetype);
                const gameplay::WeaponDef& def = session_.config().weapons.forType(type);
                emitBurst(event.position, rgbFrom(def.accent), 10, 3.5f, 0.6f, 0.3f);
                break;
            }

            case gameplay::GameEventType::MaxPowerReached: {
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::WaveClear, 0.8f);
                }
                const auto type = static_cast<gameplay::WeaponType>(event.archetype);
                const gameplay::WeaponDef& def = session_.config().weapons.forType(type);
                emitBurst(event.position, rgbFrom(def.accent), 44, 9.0f, 1.3f, 0.7f);
                break;
            }

            case gameplay::GameEventType::PlayerOverheated:
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::Overheat, 0.7f);
                }
                emitBurst(event.position + glm::vec2(0.0f, 0.8f), renderer::packRgba(255, 106, 90, 255),
                          10, 3.0f, 0.55f, 0.35f);
                break;

            case gameplay::GameEventType::ProjectileBurst: {
                const float radius = static_cast<float>(event.value) / 100.0f;
                const auto visual = static_cast<gameplay::ShotVisual>(event.archetype);
                const std::uint32_t rgb = visual == gameplay::ShotVisual::Mortar
                                              ? renderer::packRgba(255, 150, 90, 255)
                                              : renderer::packRgba(255, 220, 170, 255);
                const int count =
                    static_cast<int>(std::clamp(radius * 10.0f, 8.0f, 40.0f));
                emitBurst(event.position, rgb, count, 5.0f + radius * 1.5f, 0.6f + radius * 0.25f,
                          0.35f);
                break;
            }

            case gameplay::GameEventType::HazardHit: {
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::EnemyHit, 0.35f);
                }
                const auto temperature =
                    static_cast<gameplay::HazardTemperature>(event.temperature);
                emitBurst(event.position, hazardRgb(temperature), 4, 2.4f, 0.4f, 0.18f);
                break;
            }

            case gameplay::GameEventType::HazardDestroyed: {
                const auto size = static_cast<gameplay::HazardSize>(event.archetype);
                const auto temperature =
                    static_cast<gameplay::HazardTemperature>(event.temperature);
                const bool contact = event.value <= 0;  // rammed a ship: no score, no split
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::EnemyDestroyed,
                                 contact ? 0.55f
                                         : size == gameplay::HazardSize::Big ? 0.75f : 0.45f);
                }
                // Compact mineral debris; a Big rock cracks into three solid
                // children (emitted separately) instead of a huge explosion.
                int count = 8;
                float speed = 4.0f;
                float sizeScale = 0.55f;
                switch (size) {
                    case gameplay::HazardSize::Big:
                        count = 22;
                        speed = 6.5f;
                        sizeScale = 1.05f;
                        break;
                    case gameplay::HazardSize::Small:
                        count = 12;
                        speed = 5.0f;
                        sizeScale = 0.7f;
                        break;
                    case gameplay::HazardSize::Fragment:
                        count = 7;
                        speed = 4.0f;
                        sizeScale = 0.5f;
                        break;
                }
                emitBurst(event.position, hazardRgb(temperature), count, speed, sizeScale, 0.45f);
                // Temperature-specific flash: a quick bright burst at the crack.
                if (temperature != gameplay::HazardTemperature::Cold) {
                    emitBurst(event.position, renderer::packRgba(255, 240, 200, 255), count / 2,
                              speed * 1.4f, sizeScale * 0.7f, 0.28f);
                }
                break;
            }

            case gameplay::GameEventType::CourierSpawned:
                // Orivyn Relay enters the field: announcement chime and banners.
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::CourierEnter, 0.7f);
                }
                pushBanner("BANNER_COURIER_INCOMING", renderer::packRgba(255, 130, 180, 255),
                           1.6f, false);
                pushBanner("BANNER_COURIER_TARGET", renderer::packRgba(255, 200, 224, 255), 1.8f,
                           false);
                break;

            case gameplay::GameEventType::CourierEscapeWarning:
                // Final 3 s: cargo lights flash, warning chime and banner.
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::CourierWarning, 0.75f);
                }
                emitBurst(event.position, renderer::packRgba(255, 140, 180, 255), 12, 4.2f, 0.7f,
                          0.4f);
                pushBanner("BANNER_COURIER_WARNING", renderer::packRgba(255, 170, 96, 255), 1.8f,
                           false);
                break;

            case gameplay::GameEventType::CourierDestroyed:
                // Hull separation: pink debris plus a cyan cargo pop; the reward
                // toasts follow from updateEncounterPresentation as pickups spawn.
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::CourierDestroyed, 0.85f);
                }
                emitBurst(event.position, renderer::packRgba(255, 110, 160, 255), 46, 9.0f, 1.3f,
                          0.75f);
                emitBurst(event.position, renderer::packRgba(150, 235, 255, 255), 24, 6.0f, 0.9f,
                          0.55f);
                pushBanner("BANNER_COURIER_CAPTURED", renderer::packRgba(150, 235, 255, 255), 2.2f,
                           false);
                break;

            case gameplay::GameEventType::CourierEscaped:
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::CourierEscape, 0.7f);
                }
                pushBanner("BANNER_COURIER_ESCAPED", renderer::packRgba(255, 120, 110, 255), 1.8f,
                           false);
                break;

            case gameplay::GameEventType::SentinelArmorBlocked:
                // One audible metallic tick per throttled event (the simulation
                // emits at most one per Sentinel every 0.08 s).
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::SentinelArmorHit, 0.45f);
                }
                emitBurst(event.position, renderer::packRgba(180, 245, 255, 255), 8, 3.4f, 0.5f,
                          0.22f);
                break;

            case gameplay::GameEventType::SentinelBurstCharging:
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::SentinelCharge, 0.55f);
                }
                break;

            case gameplay::GameEventType::SentinelArmorExposed:
                if (audio_ != nullptr) {
                    audio_->play(audio::SoundEffect::SentinelVent, 0.65f);
                }
                emitBurst(event.position, renderer::packRgba(120, 230, 255, 255), 14, 4.6f, 0.7f,
                          0.35f);
                break;
        }
    }
}

void GameScene::emitEffects(float dt) {
    for (int index = 0; index < session_.playerCount(); ++index) {
        const gameplay::Player& player = session_.player(index);
        PlayerFx& fx = fx_[static_cast<std::size_t>(index)];
        const PlayerVisuals visuals = visualsFor(index);

        if (!player.isAlive()) {
            fx.lastShotsFired = player.shotsFired();
            fx.wasOverdrive = false;
            fx.wasAlive = false;
            fx.trailAccumulator = 0.0f;
            continue;
        }

        // Continuous engine trail; denser and hotter during overdrive.
        const bool overdrive = player.isOverdriveActive();
        fx.trailAccumulator += dt * (overdrive ? 170.0f : 95.0f);
        int budget = static_cast<int>(fx.trailAccumulator);
        if (budget > 0) {
            fx.trailAccumulator -= static_cast<float>(budget);
            budget = std::min(budget, 12);

            renderer::ParticleSpawnParams params;
            params.position = player.position() + glm::vec2(0.0f, -0.62f);
            params.depth = 0.01f;
            params.lifetimeMin = 0.22f;
            params.lifetimeMax = 0.55f;
            params.speedMin = 1.6f;
            params.speedMax = 4.2f;
            params.directionRad = -kPi * 0.5f;
            params.spreadRad = 0.7f;
            params.sizeStart = overdrive ? 0.85f : 0.7f;
            params.sizeEnd = 0.05f;
            params.colorStart = visuals.trailColor;
            if (overdrive) {
                params.colorStart = glm::vec4(1.0f, 0.82f, 0.42f, 0.75f);
            }
            params.colorEnd = visuals.trailColorEnd;
            particles_.emit(params, static_cast<std::uint32_t>(budget));
        }

        // Muzzle flash whenever a new shot was fired this frame.
        if (player.shotsFired() > fx.lastShotsFired) {
            fx.lastShotsFired = player.shotsFired();
            renderer::ParticleSpawnParams flash;
            flash.position = player.position() + glm::vec2(0.0f, 0.95f);
            flash.depth = 0.02f;
            flash.lifetimeMin = 0.07f;
            flash.lifetimeMax = 0.16f;
            flash.speedMin = 0.6f;
            flash.speedMax = 2.6f;
            flash.directionRad = kPi * 0.5f;
            flash.spreadRad = 1.4f;
            flash.sizeStart = 0.8f;
            flash.sizeEnd = 0.05f;
            flash.colorStart = glm::vec4(visuals.r / 255.0f, visuals.g / 255.0f,
                                         visuals.b / 255.0f, 0.9f);
            flash.colorEnd = glm::vec4(0.2f, 0.3f, 0.8f, 0.0f);
            particles_.emit(flash, 6);
        }

        // Radial burst when overdrive activates.
        if (overdrive && !fx.wasOverdrive) {
            renderer::ParticleSpawnParams burst;
            burst.position = player.position();
            burst.depth = 0.02f;
            burst.lifetimeMin = 0.25f;
            burst.lifetimeMax = 0.5f;
            burst.speedMin = 2.0f;
            burst.speedMax = 6.0f;
            burst.directionRad = 0.0f;
            burst.spreadRad = 2.0f * kPi;
            burst.sizeStart = 0.9f;
            burst.sizeEnd = 0.05f;
            burst.colorStart = glm::vec4(1.0f, 0.85f, 0.45f, 0.85f);
            burst.colorEnd = glm::vec4(1.0f, 0.35f, 0.1f, 0.0f);
            particles_.emit(burst, 28);
        }

        // Respawn arrival flash.
        if (!fx.wasAlive) {
            renderer::ParticleSpawnParams arrival;
            arrival.position = player.position();
            arrival.depth = 0.02f;
            arrival.lifetimeMin = 0.2f;
            arrival.lifetimeMax = 0.45f;
            arrival.speedMin = 1.5f;
            arrival.speedMax = 4.5f;
            arrival.directionRad = 0.0f;
            arrival.spreadRad = 2.0f * kPi;
            arrival.sizeStart = 0.8f;
            arrival.sizeEnd = 0.05f;
            arrival.colorStart = glm::vec4(visuals.r / 255.0f, visuals.g / 255.0f,
                                           visuals.b / 255.0f, 0.8f);
            arrival.colorEnd = glm::vec4(0.2f, 0.3f, 0.8f, 0.0f);
            particles_.emit(arrival, 20);
        }

        fx.wasOverdrive = overdrive;
        fx.wasAlive = true;
    }
}

void GameScene::drawShipMesh(const renderer::ShaderHandles& shaders, const gameplay::Player& player,
                             float timeSeconds) {
    if (!shipMeshReady_) {
        return;
    }
    const PlayerVisuals visuals = visualsFor(player.index());
    const PlayerFx& playerFx = fx_[static_cast<std::size_t>(player.index())];
    const bool overdrive = player.isOverdriveActive();
    // Nose yaws into the turn (a right-hand roll turns the nose clockwise).
    const float yaw = -playerFx.bank * kBankYawFactor;
    const glm::mat4 root = renderer::meshShipRootTransform(player.position(), playerFx.bank,
                                                           playerFx.pitch, yaw);
    const glm::vec4 accent(visuals.r / 255.0f, visuals.g / 255.0f, visuals.b / 255.0f, 1.0f);

    // The Raptor GLB carries six 2 s looping clips (thruster + pod-jet plumes
    // scaling, energy rings spinning); sample all of them together.
    shipModel_.evaluateAllAnimations(timeSeconds);

    renderer::MeshRenderParams params;
    params.accent = accent;
    // Strong player-coloured rim so the hull silhouette separates from the
    // dark space background, plus a raised ambient fill for the steel palette.
    params.rimColor = glm::vec4(accent.r, accent.g, accent.b, overdrive ? 1.05f : 0.70f);
    params.emissiveGain = overdrive ? 1.55f : 1.0f;
    params.blinkStrength = 0.0f;
    // Smooth lighting for the bevelled hard-surface model (no cel banding).
    params.celBands = 0.0f;
    params.specularGain = 1.1f;
    params.ambient = 0.52f;
    params.timeSeconds = timeSeconds;
    params.showFlames = true;
    shipMeshRenderer_.render(renderer::Renderer::kWorldView, shaders, shipModel_,
                             shipWhiteTexture_, root, params);
}

void GameScene::drawAdditiveEffects(const gameplay::Player& player, float timeSeconds) {
    if (!player.isAlive()) {
        return;
    }
    const PlayerVisuals visuals = visualsFor(player.index());

    // Shield bubble while invulnerable.
    if (player.isInvulnerable()) {
        const float pulse = 0.5f + 0.5f * std::sin(timeSeconds * 7.0f);
        renderer::SpriteDraw shield;
        shield.position = player.position();
        const float size = kShipSize * (1.55f + 0.08f * pulse);
        shield.size = glm::vec2(size, size);
        shield.color = renderer::packRgba(visuals.r, visuals.g, visuals.b,
                                          static_cast<std::uint8_t>(70.0f + 50.0f * pulse));
        shield.depth = 0.03f;
        batch_.draw(shield);
    }

    // Overdrive aura.
    if (player.isOverdriveActive()) {
        const float pulse = 0.5f + 0.5f * std::sin(timeSeconds * 14.0f);
        renderer::SpriteDraw aura;
        aura.position = player.position();
        const float size = kShipSize * (1.35f + 0.12f * pulse);
        aura.size = glm::vec2(size, size);
        aura.color = renderer::packRgba(255, 170, 80, static_cast<std::uint8_t>(95.0f + 45.0f * pulse));
        aura.depth = -0.02f;
        batch_.draw(aura);
    }
}

void GameScene::drawEnemies(const renderer::ShaderHandles& shaders, float timeSeconds) {
    const auto& enemies = session_.enemies().enemies();
    for (int archetypeIndex = 0; archetypeIndex < gameplay::kEnemyArchetypeCount;
         ++archetypeIndex) {
        const auto archetype = static_cast<gameplay::EnemyArchetype>(archetypeIndex);
        const std::size_t index = static_cast<std::size_t>(archetypeIndex);
        // The Sentry has its own multi-pass renderer (body + rotating plate).
        if (archetype == gameplay::EnemyArchetype::Sentinel) {
            continue;
        }
        renderer::Texture* fallbackTexture = nullptr;
        switch (archetype) {
            case gameplay::EnemyArchetype::Drone:
                fallbackTexture = &enemyDroneTexture_;
                break;
            case gameplay::EnemyArchetype::Weaver:
                fallbackTexture = &enemyWeaverTexture_;
                break;
            case gameplay::EnemyArchetype::Lancer:
                fallbackTexture = &enemyLancerTexture_;
                break;
            case gameplay::EnemyArchetype::Sentinel:
                break;  // drawn by drawSentinels
        }
        const bool art = enemyArt_[index];
        const EnemyLayers& layers = enemyLayers_[index];
        // Lancer has no `over` layer: its folded wings, cannons and shoulders
        // are part of `base`. The winged archetypes need the full four-layer set.
        const bool layered =
            art && layers.hasBase && layers.hasHead && layers.base.isValid() &&
            layers.head.isValid() &&
            (archetype == gameplay::EnemyArchetype::Lancer ||
             (layers.hasWing && layers.hasOver && layers.wing.isValid() &&
              layers.over.isValid()));
        if (!layered && (fallbackTexture == nullptr || !fallbackTexture->isValid())) {
            continue;
        }
        const std::uint32_t accent = enemyRgb(archetype);
        for (const gameplay::Enemy& enemy : enemies) {
            if (!enemy.alive || static_cast<int>(enemy.archetype) != archetypeIndex) {
                continue;
            }
            const float size = enemyDrawSize(enemy.archetype, art);
            // Per-enemy phase so a formation never moves in lockstep.
            const float phase =
                static_cast<float>(enemy.slot) * 1.37f + enemy.position.x * 0.55f;
            glm::vec2 position = enemy.position;
            float hullRotation = 0.0f;
            float hullBank = 0.0f;
            float hullPitch = std::clamp(enemy.velocity.y * 0.012f, -0.06f, 0.06f);
            float wingAngle = 0.0f;
            float headAngle = 0.0f;
            glm::vec2 headOffset{0.0f, 0.0f};
            glm::vec2 wingPivot{0.0f, 0.0f};
            glm::vec2 neckPivot{0.0f, 0.0f};
            float lampSpeed = 2.4f;
            switch (archetype) {
                case gameplay::EnemyArchetype::Drone: {
                    // Winged trooper: both wings hinge at the wing root around
                    // one beat; the hull only bobs slightly with each downstroke.
                    const float flap = timeSeconds * 17.0f + phase;
                    wingAngle = 0.17f * std::sin(flap) - 0.03f;
                    position.y += 0.014f * std::sin(flap + 0.9f);
                    hullRotation = 0.016f * std::sin(flap + 1.4f);
                    // Lean into the formation's horizontal drift.
                    hullBank = std::clamp(enemy.velocity.x * 0.35f, -0.24f, 0.24f);
                    lampSpeed = 2.8f;
                    wingPivot = kDroneWingPivot;
                    neckPivot = kDroneNeckPivot;
                    const float look = timeSeconds * 1.9f + phase * 1.3f + 0.5f;
                    headAngle =
                        0.070f * std::sin(look) + 0.015f * std::sin(look * 2.0f + 0.4f);
                    headOffset = {0.010f * std::sin(look + 0.6f),
                                  0.014f * std::sin(look * 2.0f + 0.2f)};
                    break;
                }
                case gameplay::EnemyArchetype::Weaver: {
                    // Long swept wings beat slower and wider than the Drone's;
                    // the wide weave rolls the hull into every turn.
                    const float flap = timeSeconds * 13.5f + phase;
                    wingAngle = 0.21f * std::sin(flap) - 0.04f;
                    position.y += 0.016f * std::sin(flap + 0.8f);
                    hullRotation = 0.018f * std::sin(flap + 1.3f);
                    hullBank = std::clamp(enemy.velocity.x * 0.075f, -0.42f, 0.42f);
                    lampSpeed = 2.2f;
                    wingPivot = kWeaverWingPivot;
                    neckPivot = kWeaverNeckPivot;
                    const float look = timeSeconds * 1.6f + phase * 1.3f + 1.1f;
                    headAngle =
                        0.065f * std::sin(look) + 0.014f * std::sin(look * 2.0f + 0.4f);
                    headOffset = {0.009f * std::sin(look + 0.6f),
                                  0.012f * std::sin(look * 2.0f + 0.2f)};
                    break;
                }
                case gameplay::EnemyArchetype::Lancer: {
                    // Heavy armoured chassis: folded wings, so the whole hull
                    // rocks like a hovering gunship while the big head sways
                    // at the neck with a slower, heavier beat. A slow idle
                    // bank makes the hover read as 3D.
                    const float rock = timeSeconds * 2.2f + phase;
                    hullRotation = 0.045f * std::sin(rock);
                    hullBank = 0.055f * std::sin(rock * 0.6f + 0.7f);
                    position.y += 0.030f * std::sin(rock * 1.3f + 0.8f);
                    lampSpeed = 1.7f;
                    neckPivot = kLancerNeckPivot;
                    const float look = timeSeconds * 2.1f + phase + 0.5f;
                    headAngle =
                        0.090f * std::sin(look) + 0.020f * std::sin(look * 2.0f + 0.4f);
                    headOffset = {0.022f * std::sin(look - 0.5f),
                                  0.028f * std::sin(look * 2.0f + 0.9f)};
                    break;
                }
                case gameplay::EnemyArchetype::Sentinel:
                    break;  // drawn by drawSentinels
            }

            renderer::SpriteDraw body;
            body.position = position;
            body.size = {size, size};
            body.rotation = hullRotation + hullBank * kBankYawFactor;
            body.color = renderer::packRgba(255, 255, 255, 255);
            body.depth = 0.01f;
            body.bank = hullBank;
            body.pitch = hullPitch;
            body.perspective = kSpritePerspective;
            if (art) {
                const float hit = std::clamp(enemy.hitFlash / 0.12f, 0.0f, 1.0f);
                // Brief burn-in when an enemy spawns, brighter emissive + rim on hit.
                body.fx.posterize = 6.0f;
                body.fx.saturation = 1.06f;
                body.fx.emissive = 0.34f + 1.6f * hit;
                body.fx.pulse = hit > 0.0f ? 0.9f : 0.10f;
                body.fx.rimStrength = 0.70f + 0.6f * hit;
                body.fx.rimColor = accent;
                body.fx.dissolve = std::clamp(1.0f - enemy.age / 0.28f, 0.0f, 1.0f);
                // Hull lamps (backpack strips, wing lamps, shoulder rings,
                // vents) blink on and off asynchronously; the lamp map keeps
                // eyes, beaks and firing tubes out of the blink and glow.
                body.fx.blink = 0.80f;
                body.fx.blinkSpeed = lampSpeed;
            }

            if (!layered) {
                // Procedural stand-in (or a missing layer): rigid whole sprite
                // with hull motion only; the quad is never squashed.
                const renderer::Texture* lamp =
                    enemyLampArt_[index] ? &enemyLampTextures_[index] : nullptr;
                batch_.begin(renderer::Renderer::kWorldView, shaders, *fallbackTexture,
                             renderer::BlendMode::Alpha, lamp);
                batch_.draw(body);
                batch_.end();
                continue;
            }

            // Painter's order of the source SVG: base -> port/starboard wings
            // -> over -> head, so the shoulders keep covering the wing roots
            // and the head stays above the harness and launcher. Each layer
            // binds its own lamp map so hinged parts keep their own lights.
            batch_.begin(renderer::Renderer::kWorldView, shaders, layers.base,
                         renderer::BlendMode::Alpha,
                         layers.hasBaseLamp ? &layers.baseLamp : nullptr);
            batch_.draw(body);
            if (layers.hasWing) {
                batch_.begin(renderer::Renderer::kWorldView, shaders, layers.wing,
                             renderer::BlendMode::Alpha,
                             layers.hasWingLamp ? &layers.wingLamp : nullptr);
                batch_.draw(hingeLayer(body, wingPivot, wingAngle, false));
                batch_.draw(hingeLayer(body, wingPivot, wingAngle, true));
            }
            if (layers.hasOver) {
                batch_.begin(renderer::Renderer::kWorldView, shaders, layers.over,
                             renderer::BlendMode::Alpha,
                             layers.hasOverLamp ? &layers.overLamp : nullptr);
                batch_.draw(body);
            }
            renderer::SpriteDraw head = hingeLayer(body, neckPivot, headAngle, false);
            head.position += headOffset;
            head.pivotOffset = body.position - head.position;
            batch_.begin(renderer::Renderer::kWorldView, shaders, layers.head,
                         renderer::BlendMode::Alpha,
                         layers.hasHeadLamp ? &layers.headLamp : nullptr);
            batch_.draw(head);
            batch_.end();
        }
    }
}

void GameScene::drawHazards(const renderer::ShaderHandles& shaders, float timeSeconds) {
    const auto& hazards = session_.hazards().hazards();
    for (int sizeIndex = 0; sizeIndex < gameplay::kHazardSizeCount; ++sizeIndex) {
        const std::size_t index = static_cast<std::size_t>(sizeIndex);
        if (!hazardArt_[index] || !hazardTextures_[index].isValid()) {
            continue;
        }
        const auto size = static_cast<gameplay::HazardSize>(sizeIndex);
        bool any = false;
        for (const gameplay::Hazard& hazard : hazards) {
            if (hazard.alive && hazard.size == size) {
                any = true;
                break;
            }
        }
        if (!any) {
            continue;
        }

        // Solid rock: posterized albedo, neon rim in the temperature colour and
        // a white burn on hit. Rotation is presentation only (collision stays a
        // circle), driven by the hazard's own angular speed.
        batch_.begin(renderer::Renderer::kWorldView, shaders, hazardTextures_[index],
                     renderer::BlendMode::Alpha);
        for (const gameplay::Hazard& hazard : hazards) {
            if (!hazard.alive || hazard.size != size) {
                continue;
            }
            renderer::SpriteDraw rock;
            rock.position = hazard.position;
            rock.size = {hazard.visualDiameter, hazard.visualDiameter};
            rock.rotation = hazard.rotation * (kPi / 180.0f);
            rock.depth = 0.02f;
            const glm::vec3 tint = hazardTint(hazard.temperature);
            rock.color = renderer::packRgba(static_cast<std::uint8_t>(tint.r * 255.0f),
                                            static_cast<std::uint8_t>(tint.g * 255.0f),
                                            static_cast<std::uint8_t>(tint.b * 255.0f), 255);
            const float hit = std::clamp(hazard.hitFlash / 0.12f, 0.0f, 1.0f);
            rock.fx.posterize = 5.0f;
            rock.fx.saturation = 1.05f;
            rock.fx.emissive = 0.24f + 1.5f * hit;
            rock.fx.pulse = hit > 0.0f ? 0.85f : 0.08f;
            rock.fx.rimStrength = 0.55f + 0.55f * hit;
            rock.fx.rimColor = hazardRgb(hazard.temperature);
            batch_.draw(rock);
        }
        batch_.end();

        if (!hazardHeatArt_[index] || !hazardHeatTextures_[index].isValid()) {
            continue;
        }
        bool anyHeated = false;
        for (const gameplay::Hazard& hazard : hazards) {
            if (hazard.alive && hazard.size == size &&
                hazard.temperature != gameplay::HazardTemperature::Cold) {
                anyHeated = true;
                break;
            }
        }
        if (!anyHeated) {
            continue;
        }
        // Heated fissures glow additively on top of the rock, feeding bloom.
        batch_.begin(renderer::Renderer::kWorldView, shaders, hazardHeatTextures_[index],
                     renderer::BlendMode::Additive);
        for (const gameplay::Hazard& hazard : hazards) {
            if (!hazard.alive || hazard.size != size ||
                hazard.temperature == gameplay::HazardTemperature::Cold) {
                continue;
            }
            const bool solar = hazard.temperature == gameplay::HazardTemperature::Solar;
            const float flicker =
                0.82f + 0.18f * std::sin(timeSeconds * (solar ? 7.0f : 5.0f) +
                                         hazard.position.x * 1.7f + hazard.rotation * 0.05f);
            const float strength = (solar ? 1.0f : 0.74f) * flicker;
            renderer::SpriteDraw heat;
            heat.position = hazard.position;
            heat.size = {hazard.visualDiameter, hazard.visualDiameter};
            heat.rotation = hazard.rotation * (kPi / 180.0f);
            heat.color = renderer::packRgba(
                255, 255, 255,
                static_cast<std::uint8_t>(std::clamp(strength * 255.0f, 0.0f, 255.0f)));
            heat.depth = 0.025f;
            batch_.draw(heat);
        }
        batch_.end();
    }
}

void GameScene::drawSentinels(const renderer::ShaderHandles& shaders, float timeSeconds) {
    if (!sentinelArt_ || !sentinelTexture_.isValid()) {
        return;  // no procedural stand-in: the Sentry art is the sprite
    }
    const auto& enemies = session_.enemies().enemies();
    bool any = false;
    for (const gameplay::Enemy& enemy : enemies) {
        if (enemy.alive && enemy.archetype == gameplay::EnemyArchetype::Sentinel) {
            any = true;
            break;
        }
    }
    if (!any) {
        return;
    }

    const glm::vec2 canvas{1.80f, 1.70f};
    const std::uint32_t cyan = enemyRgb(gameplay::EnemyArchetype::Sentinel);

    // Solid pass: mechanical hull with a subtle hover rock, asymmetric amber
    // rim on elite units only through the extra seam strips below.
    batch_.begin(renderer::Renderer::kWorldView, shaders, sentinelTexture_,
                 renderer::BlendMode::Alpha);
    for (const gameplay::Enemy& enemy : enemies) {
        if (!enemy.alive || enemy.archetype != gameplay::EnemyArchetype::Sentinel) {
            continue;
        }
        const float scale = enemy.elite ? 1.12f : 1.0f;
        const float phase = enemy.position.x * 0.4f;
        const float hit = std::clamp(enemy.hitFlash / 0.12f, 0.0f, 1.0f);
        const bool charging = enemy.sentinelState == gameplay::SentinelState::Aiming;
        renderer::SpriteDraw body;
        body.position = enemy.position;
        body.size = {canvas.x * scale, canvas.y * scale};
        body.rotation = 0.035f * std::sin(timeSeconds * 2.2f + phase);
        body.color = renderer::packRgba(255, 255, 255, 255);
        body.depth = 0.02f;
        body.fx.posterize = 5.0f;
        body.fx.saturation = 1.08f;
        body.fx.emissive = 0.24f + 1.55f * hit + (charging ? 0.28f : 0.0f);
        body.fx.pulse = hit > 0.0f ? 0.85f : (charging ? 0.5f : 0.10f);
        body.fx.rimStrength = 0.68f + 0.65f * hit;
        body.fx.rimColor = cyan;
        body.fx.dissolve = std::clamp(1.0f - enemy.age / 0.28f, 0.0f, 1.0f);
        batch_.draw(body);
    }
    batch_.end();

    // The plate rotates independently of the body. Art is authored facing
    // down (armorAngle -90 degrees), so the draw rotation is angle + 90.
    if (sentinelArmorArt_ && sentinelArmorTexture_.isValid()) {
        bool plateVisible = false;
        for (const gameplay::Enemy& enemy : enemies) {
            if (enemy.alive && enemy.archetype == gameplay::EnemyArchetype::Sentinel &&
                enemy.ventRemaining <= 0.0f) {
                plateVisible = true;
                break;
            }
        }
        if (plateVisible) {
            batch_.begin(renderer::Renderer::kWorldView, shaders, sentinelArmorTexture_,
                         renderer::BlendMode::Alpha);
            for (const gameplay::Enemy& enemy : enemies) {
                if (!enemy.alive || enemy.archetype != gameplay::EnemyArchetype::Sentinel ||
                    enemy.ventRemaining > 0.0f) {
                    continue;
                }
                const float scale = enemy.elite ? 1.12f : 1.0f;
                renderer::SpriteDraw plate;
                plate.position = enemy.position;
                plate.size = {canvas.x * scale, canvas.y * scale};
                plate.rotation =
                    glm::radians(enemy.armorAngle + 90.0f) +
                    0.035f * std::sin(timeSeconds * 2.2f + enemy.position.x * 0.4f);
                plate.color = renderer::packRgba(255, 255, 255, 255);
                plate.depth = 0.025f;
                plate.fx.posterize = 5.0f;
                plate.fx.emissive = 0.28f + (enemy.sentinelState ==
                                                     gameplay::SentinelState::Bursting
                                                 ? 0.20f
                                                 : 0.0f);
                plate.fx.rimStrength = 0.60f;
                plate.fx.rimColor = cyan;
                batch_.draw(plate);
            }
            batch_.end();
        }
    }

    // Exposed central machinery during the fixed one-second venting window.
    if (sentinelExposedArt_ && sentinelExposedTexture_.isValid()) {
        bool exposed = false;
        for (const gameplay::Enemy& enemy : enemies) {
            if (enemy.alive && enemy.archetype == gameplay::EnemyArchetype::Sentinel &&
                enemy.ventRemaining > 0.0f) {
                exposed = true;
                break;
            }
        }
        if (exposed) {
            batch_.begin(renderer::Renderer::kWorldView, shaders, sentinelExposedTexture_,
                         renderer::BlendMode::Additive);
            for (const gameplay::Enemy& enemy : enemies) {
                if (!enemy.alive || enemy.archetype != gameplay::EnemyArchetype::Sentinel ||
                    enemy.ventRemaining <= 0.0f) {
                    continue;
                }
                const float scale = enemy.elite ? 1.12f : 1.0f;
                const float pulse = 0.72f + 0.28f * std::sin(timeSeconds * 18.0f);
                renderer::SpriteDraw core;
                core.position = enemy.position;
                core.size = {canvas.x * scale, canvas.y * scale};
                core.color = renderer::packRgba(
                    255, 255, 255, static_cast<std::uint8_t>(235.0f * pulse));
                core.depth = 0.03f;
                core.fx.emissive = 0.45f;
                batch_.draw(core);
            }
            batch_.end();
        }
    }

    // Sensor charge: the glow grows through the 0.55 s telegraph so the burst
    // is never unannounced, and the same cue feeds bloom.
    bool charging = false;
    for (const gameplay::Enemy& enemy : enemies) {
        if (enemy.alive && enemy.archetype == gameplay::EnemyArchetype::Sentinel &&
            enemy.sentinelState == gameplay::SentinelState::Aiming) {
            charging = true;
            break;
        }
    }
    if (charging) {
        batch_.begin(renderer::Renderer::kWorldView, shaders, glowTexture_,
                     renderer::BlendMode::Additive);
        for (const gameplay::Enemy& enemy : enemies) {
            if (!enemy.alive || enemy.archetype != gameplay::EnemyArchetype::Sentinel ||
                enemy.sentinelState != gameplay::SentinelState::Aiming) {
                continue;
            }
            const float telegraph = std::max(0.01f, session_.config().sentinel.burst.telegraphDuration);
            const float charge = std::clamp(1.0f - enemy.burstTimer / telegraph, 0.0f, 1.0f);
            renderer::SpriteDraw halo;
            halo.position = enemy.position;
            halo.size = {canvas.x * 1.45f, canvas.y * 1.45f};
            halo.color = renderer::packRgba(
                90, 220, 245, static_cast<std::uint8_t>(45.0f + 115.0f * charge));
            halo.depth = 0.019f;
            batch_.draw(halo);
        }
        batch_.end();
    }
}

void GameScene::drawCourier(const renderer::ShaderHandles& shaders, float timeSeconds) {
    const gameplay::Courier& c = session_.courier();
    const bool destroyedDebris = c.resolved && c.destroyed;
    if (!c.alive && !destroyedDebris) {
        return;
    }
    if (destroyedDebris && c.resolvedAge > 1.5f) {
        return;  // hull debris and cradle have finished fading
    }
    const glm::vec2 canvas{c.visualWidth, c.visualHeight};
    const std::uint32_t pink = renderer::packRgba(255, 96, 157, 255);
    const std::uint32_t cyan = renderer::packRgba(91, 229, 242, 255);
    const bool warning = !c.resolved && c.state == gameplay::CourierState::EscapeWarning;
    const bool departing = c.state == gameplay::CourierState::Escaping;
    const float hit = std::clamp(c.hitFlash / 0.12f, 0.0f, 1.0f);

    // --- Solid pass: the skiff, or the two separated hull halves ------------
    if (courierArt_ && courierTexture_.isValid()) {
        batch_.begin(renderer::Renderer::kWorldView, shaders, courierTexture_,
                     renderer::BlendMode::Alpha);
        if (destroyedDebris) {
            // Hull separation: the curved halves drift apart, rotate out and fade.
            const float t = std::clamp(c.resolvedAge / 0.55f, 0.0f, 1.0f);
            const float ease = 1.0f - (1.0f - t) * (1.0f - t);
            const float fade = std::clamp(1.0f - (c.resolvedAge - 0.35f) / 0.85f, 0.0f, 1.0f);
            const std::uint8_t alpha = static_cast<std::uint8_t>(255.0f * fade);
            if (alpha > 0) {
                const float sep = ease * 1.35f;
                const auto drawHalf = [&](renderer::Texture& texture, bool art, float side) {
                    if (!art || !texture.isValid()) {
                        return;
                    }
                    renderer::SpriteDraw half;
                    half.position = c.position + glm::vec2(side * sep, side * 0.13f * ease);
                    half.size = canvas;
                    half.rotation = c.rotation + side * 0.52f * ease;
                    half.color = renderer::packRgba(255, 255, 255, alpha);
                    half.depth = 0.036f;
                    half.fx.posterize = 5.0f;
                    half.fx.emissive = 0.30f + 0.50f * (1.0f - ease);
                    half.fx.rimStrength = 0.55f;
                    half.fx.rimColor = pink;
                    batch_.draw(half);
                };
                drawHalf(courierHullLeftTexture_, courierHullLeftArt_, -1.0f);
                drawHalf(courierHullRightTexture_, courierHullRightArt_, 1.0f);
            }
        } else {
            renderer::SpriteDraw skiff;
            skiff.position = c.position;
            skiff.size = canvas;
            skiff.rotation = c.rotation;
            skiff.color = renderer::packRgba(255, 255, 255, 255);
            skiff.depth = 0.036f;
            skiff.fx.posterize = 5.0f;
            skiff.fx.saturation = 1.08f;
            skiff.fx.emissive = (departing ? 0.55f : 0.26f) + 1.6f * hit + (warning ? 0.20f : 0.0f);
            skiff.fx.pulse = hit > 0.0f ? 0.85f : (warning ? 0.55f : 0.10f);
            skiff.fx.rimStrength = 0.62f + 0.5f * hit;
            skiff.fx.rimColor = pink;
            batch_.draw(skiff);
        }
        batch_.end();
    }

    // The intact cyan-white cargo cradle briefly remains centred after the
    // hull splits, then fades as the Weapon Beacon and Star Core emerge.
    if (destroyedDebris && courierCradleArt_ && courierCradleTexture_.isValid()) {
        const float cradleAlpha = std::clamp(1.0f - (c.resolvedAge - 0.65f) / 0.5f, 0.0f, 1.0f);
        if (cradleAlpha > 0.0f) {
            batch_.begin(renderer::Renderer::kWorldView, shaders, courierCradleTexture_,
                         renderer::BlendMode::Alpha);
            renderer::SpriteDraw cradle;
            cradle.position = c.position;
            cradle.size = canvas;
            cradle.rotation = c.rotation * 0.5f;
            cradle.color = renderer::packRgba(255, 255, 255,
                                              static_cast<std::uint8_t>(255.0f * cradleAlpha));
            cradle.depth = 0.037f;
            cradle.fx.emissive = 0.35f;
            cradle.fx.rimStrength = 0.45f;
            cradle.fx.rimColor = cyan;
            batch_.draw(cradle);
            batch_.end();
        }
    }

    // --- Additive pass: pink halo, cargo-cradle glow and target marker ------
    if (!destroyedDebris) {
        const float flicker = warning ? 0.75f + 0.25f * std::sin(timeSeconds * 9.0f)
                                      : 0.85f + 0.15f * std::sin(timeSeconds * 3.1f);
        batch_.begin(renderer::Renderer::kWorldView, shaders, glowTexture_,
                     renderer::BlendMode::Additive);
        renderer::SpriteDraw halo;
        halo.position = c.position;
        halo.size = {canvas.x * 1.85f, canvas.y * 1.85f};
        halo.color =
            renderer::packRgba(255, 110, 170, static_cast<std::uint8_t>(60.0f * flicker));
        halo.depth = 0.03f;
        batch_.draw(halo);
        batch_.end();
    }

    if (courierCradleArt_ && courierCradleTexture_.isValid()) {
        float glow = 0.0f;
        if (destroyedDebris) {
            glow = std::clamp(1.0f - c.resolvedAge / 1.15f, 0.0f, 1.0f) *
                   (0.70f + 0.30f * std::sin(timeSeconds * 22.0f));
        } else {
            // Cargo lights: steady breathing glow in flight, fast flash in the
            // final 3 s escape warning.
            glow = warning ? 0.40f + 0.60f * std::abs(std::sin(timeSeconds * 9.0f))
                           : 0.38f + 0.14f * std::sin(timeSeconds * 4.0f);
            glow = std::min(1.0f, glow + 0.5f * hit);
            if (departing) {
                glow *= 0.7f;
            }
        }
        if (glow > 0.01f) {
            batch_.begin(renderer::Renderer::kWorldView, shaders, courierCradleTexture_,
                         renderer::BlendMode::Additive);
            renderer::SpriteDraw cargo;
            cargo.position = c.position;
            cargo.size = canvas;
            cargo.rotation = destroyedDebris ? c.rotation * 0.5f : c.rotation;
            cargo.color = renderer::packRgba(
                255, 255, 255,
                static_cast<std::uint8_t>(std::clamp(glow, 0.0f, 1.0f) * 255.0f));
            cargo.depth = 0.042f;
            batch_.draw(cargo);
            batch_.end();
        }
    }

    // Target marker: two crisp corner brackets and a health strip above the
    // skiff, pulsing harder in the final 3 s (countdown text lives in drawHud).
    if (c.alive && c.targetable && !c.resolved && markerTexture_.isValid()) {
        const float hx = canvas.x * 0.60f;
        const float hy = canvas.y * 0.60f;
        const float pulse = warning ? 0.55f + 0.45f * std::sin(timeSeconds * 14.0f)
                                    : 0.60f + 0.25f * std::sin(timeSeconds * 5.0f);
        const std::uint32_t markerRgb = warning ? renderer::packRgba(255, 150, 96, 255)
                                                : renderer::packRgba(255, 120, 175, 255);
        const std::uint8_t markerAlpha =
            static_cast<std::uint8_t>(std::clamp(pulse, 0.0f, 1.0f) * 235.0f);
        const std::uint32_t markerColor =
            (markerRgb & 0x00FFFFFFu) | (static_cast<std::uint32_t>(markerAlpha) << 24);
        batch_.begin(renderer::Renderer::kWorldView, shaders, markerTexture_,
                     renderer::BlendMode::Additive);
        for (int sx = -1; sx <= 1; sx += 2) {
            for (int sy = -1; sy <= 1; sy += 2) {
                const glm::vec2 corner{c.position.x + static_cast<float>(sx) * hx,
                                       c.position.y + static_cast<float>(sy) * hy};
                renderer::SpriteDraw armH;
                armH.position = corner - glm::vec2(static_cast<float>(sx) * 0.19f, 0.0f);
                armH.size = {0.44f, 0.07f};
                armH.color = markerColor;
                armH.depth = 0.06f;
                batch_.draw(armH);
                renderer::SpriteDraw armV;
                armV.position = corner - glm::vec2(0.0f, static_cast<float>(sy) * 0.19f);
                armV.size = {0.07f, 0.44f};
                armV.color = markerColor;
                armV.depth = 0.06f;
                batch_.draw(armV);
            }
        }
        // Health strip above the skiff: dark track plus a proportional fill.
        const float barY = c.position.y + hy + 0.22f;
        const float barW = 1.50f;
        const float barH = 0.09f;
        renderer::SpriteDraw track;
        track.position = {c.position.x, barY};
        track.size = {barW + 0.07f, barH + 0.07f};
        track.color = renderer::packRgba(96, 70, 96, 150);
        track.depth = 0.06f;
        batch_.draw(track);
        const float frac = c.maxHealth > 0 ? std::clamp(static_cast<float>(c.health) /
                                                            static_cast<float>(c.maxHealth),
                                                        0.0f, 1.0f)
                                           : 0.0f;
        if (frac > 0.0f) {
            const float fillW = barW * frac;
            renderer::SpriteDraw fill;
            fill.position = {c.position.x - barW * 0.5f + fillW * 0.5f, barY};
            fill.size = {fillW, barH};
            fill.color = warning ? renderer::packRgba(255, 170, 96, 255)
                                 : renderer::packRgba(255, 130, 185, 255);
            fill.depth = 0.065f;
            batch_.draw(fill);
        }
        batch_.end();
    }
}

void GameScene::drawEnemyShots(const renderer::ShaderHandles& shaders) {
    const auto& shots = session_.enemyShots().shots();

    // Courier bolt (Phase 6d-2B): short tapered pink pellet pointing down, so it
    // shares the egg rotation convention (velocity + 90 deg). Alpha blended with
    // its own bright core; the additive halo is added in render().
    if (courierBoltArt_ && courierBoltTexture_.isValid()) {
        bool started = false;
        for (const gameplay::EnemyShot& shot : shots) {
            if (!shot.alive || shot.archetype != gameplay::kCourierShotArchetype) {
                continue;
            }
            if (!started) {
                batch_.begin(renderer::Renderer::kWorldView, shaders, courierBoltTexture_,
                             renderer::BlendMode::Alpha);
                started = true;
            }
            const float rotation = std::atan2(shot.velocity.y, shot.velocity.x) + kPi * 0.5f;
            renderer::SpriteDraw bolt;
            bolt.position = shot.position;
            bolt.size = {0.46f, 0.86f};
            bolt.rotation = rotation;
            bolt.color = renderer::packRgba(255, 255, 255, 245);
            bolt.depth = 0.07f;
            bolt.fx.emissive = 0.5f;
            bolt.fx.pulse = 0.30f;
            bolt.fx.rimStrength = 0.40f;
            bolt.fx.rimColor = renderer::packRgba(255, 123, 174, 255);
            batch_.draw(bolt);
        }
        if (started) {
            batch_.end();
        }
    }

    // Delivered egg art: one alpha batch per archetype texture. The egg sprite
    // faces down (broad rounded end leads), so it is rotated by velocity + 90 deg.
    for (int a = 0; a < gameplay::kEnemyArchetypeCount; ++a) {
        if (!enemyEggArt_[static_cast<std::size_t>(a)]) {
            continue;
        }
        const auto archetype = static_cast<gameplay::EnemyArchetype>(a);
        const std::uint32_t accent = enemyRgb(archetype);
        bool started = false;
        for (const gameplay::EnemyShot& shot : shots) {
            if (!shot.alive || static_cast<int>(shot.archetype) != a) {
                continue;
            }
            if (!started) {
                batch_.begin(renderer::Renderer::kWorldView, shaders,
                             enemyEggTextures_[static_cast<std::size_t>(a)],
                             renderer::BlendMode::Alpha);
                started = true;
            }
            const float rotation = std::atan2(shot.velocity.y, shot.velocity.x) + kPi * 0.5f;
            renderer::SpriteDraw egg;
            egg.position = shot.position;
            egg.size = archetype == gameplay::EnemyArchetype::Sentinel
                           ? glm::vec2{0.46f, 0.86f}
                           : glm::vec2{0.82f, 0.98f};
            egg.rotation = rotation;
            egg.color = renderer::packRgba(255, 255, 255, 245);
            egg.depth = 0.07f;
            egg.fx.emissive = 0.5f;
            egg.fx.pulse = 0.35f;
            egg.fx.rimStrength = 0.45f;
            egg.fx.rimColor = accent;
            batch_.draw(egg);
        }
        if (started) {
            batch_.end();
        }
    }

    // Procedural fallback for any enemy shot whose art is missing (courier bolts
    // included when bolt_courier_128.png is absent).
    const auto hasShotArt = [&](const gameplay::EnemyShot& shot) {
        if (shot.archetype == gameplay::kCourierShotArchetype) {
            return courierBoltArt_;
        }
        return shot.archetype < gameplay::kEnemyArchetypeCount &&
               enemyEggArt_[static_cast<std::size_t>(shot.archetype)];
    };
    bool anyFallback = false;
    for (const gameplay::EnemyShot& shot : shots) {
        if (shot.alive && !hasShotArt(shot)) {
            anyFallback = true;
            break;
        }
    }
    if (!anyFallback) {
        return;
    }
    batch_.begin(renderer::Renderer::kWorldView, shaders, glowTexture_,
                 renderer::BlendMode::Additive);
    for (const gameplay::EnemyShot& shot : shots) {
        if (!shot.alive || hasShotArt(shot)) {
            continue;
        }
        const bool courierBolt = shot.archetype == gameplay::kCourierShotArchetype;
        const float rotation = std::atan2(shot.velocity.y, shot.velocity.x) - kPi * 0.5f;
        renderer::SpriteDraw bolt;
        bolt.position = shot.position;
        bolt.size = courierBolt ? glm::vec2{0.4f, 0.9f} : glm::vec2{0.62f, 1.3f};
        bolt.rotation = rotation;
        bolt.color = courierBolt ? renderer::packRgba(255, 123, 174, 235)
                                 : renderer::packRgba(255, 110, 84, 235);
        bolt.depth = 0.07f;
        batch_.draw(bolt);

        renderer::SpriteDraw core;
        core.position = shot.position;
        core.size = courierBolt ? glm::vec2{0.2f, 0.46f} : glm::vec2{0.28f, 0.62f};
        core.rotation = rotation;
        core.color = renderer::packRgba(255, 240, 220, 235);
        core.depth = 0.08f;
        batch_.draw(core);
    }
    batch_.end();
}

void GameScene::drawPlayerBolts(const renderer::ShaderHandles& shaders) {
    const auto& projectiles = session_.projectiles().projectiles();
    for (int owner = 0; owner < 2; ++owner) {
        if (!playerBoltArt_[static_cast<std::size_t>(owner)]) {
            continue;
        }
        // Bolts take the accent colour of the weapon beacon the player is
        // currently carrying (Pulse Repeater cyan, Nova Scatter gold, Prism
        // Lance magenta, Cinder Mortar ember, Arc Coil teal).
        const gameplay::WeaponDef& weaponDef =
            session_.config().weapons.forType(session_.player(owner).weapon().type);
        const std::uint32_t boltColor = rgbFrom(weaponDef.accent, 255);
        bool any = false;
        for (const gameplay::Projectile& projectile : projectiles) {
            if (projectile.alive && projectile.owner == owner) {
                any = true;
                break;
            }
        }
        if (!any) {
            continue;
        }
        batch_.begin(renderer::Renderer::kWorldView, shaders,
                     playerBoltTextures_[static_cast<std::size_t>(owner)],
                     renderer::BlendMode::Additive);
        for (const gameplay::Projectile& projectile : projectiles) {
            if (!projectile.alive || projectile.owner != owner) {
                continue;
            }
            // The delivered bolt art points up (nose at the top, fading tail at
            // the bottom), drawn additively with no dark contour.
            glm::vec2 size{0.80f, 1.65f};
            float rotation = std::atan2(projectile.velocity.y, projectile.velocity.x) - kPi * 0.5f;
            switch (static_cast<gameplay::ShotVisual>(projectile.visual)) {
                case gameplay::ShotVisual::Bolt:
                    break;
                case gameplay::ShotVisual::Heavy:
                    size = {1.40f, 2.40f};
                    break;
                case gameplay::ShotVisual::Lance:
                    size = {0.52f, 3.05f};
                    break;
                case gameplay::ShotVisual::Mortar:
                    size = {1.15f, 1.15f};
                    rotation = 0.0f;
                    break;
                case gameplay::ShotVisual::Arc:
                    size = {0.68f, 1.20f};
                    break;
            }
            renderer::SpriteDraw bolt;
            bolt.position = projectile.position;
            bolt.size = size;
            bolt.rotation = rotation;
            bolt.color = boltColor;
            bolt.depth = 0.05f;
            // Desaturate the lance art to luminance and let the accent tint
            // supply the hue. Emissive is kept low: the additive blend already
            // brightens the core, and a strong boost pushes every channel past
            // the tonemap shoulder, which would wash the colour out to white.
            bolt.fx.saturation = 0.0f;
            bolt.fx.emissive = 0.08f;
            bolt.fx.pulse = 0.15f;
            batch_.draw(bolt);
        }
        batch_.end();
    }
}

void GameScene::drawPickups(const renderer::ShaderHandles& shaders, float timeSeconds) {
    const auto& pickups = session_.pickups().pickups();
    bool anyCore = false;
    bool anyBeacon = false;
    for (const gameplay::Pickup& pickup : pickups) {
        if (!pickup.alive) {
            continue;
        }
        if (pickup.type == gameplay::PickupType::StarCore) {
            anyCore = true;
        } else {
            anyBeacon = true;
        }
    }

    if (anyCore) {
        batch_.begin(renderer::Renderer::kWorldView, shaders, pickupCoreTexture_,
                     renderer::BlendMode::Alpha);
        for (const gameplay::Pickup& pickup : pickups) {
            if (!pickup.alive || pickup.type != gameplay::PickupType::StarCore) {
                continue;
            }
            const float pulse = 0.88f + 0.12f * std::sin(timeSeconds * 6.0f + pickup.phase);
            renderer::SpriteDraw sprite;
            sprite.position = pickup.position;
            sprite.size = glm::vec2(1.45f * pulse, 1.45f * pulse);
            // The delivered sprite carries its own white-cyan palette, so it is
            // drawn untinted; the procedural orb keeps its cool tint.
            sprite.color = pickupCoreArt_ ? renderer::packRgba(255, 255, 255, 255)
                                          : renderer::packRgba(225, 246, 255, 245);
            sprite.depth = 0.03f;
            if (pickupCoreArt_) {
                sprite.fx.emissive = 0.55f;
                sprite.fx.pulse = 0.30f;
                sprite.fx.rimStrength = 0.55f;
                sprite.fx.rimColor = renderer::packRgba(150, 225, 255, 255);
            }
            batch_.draw(sprite);
        }
        batch_.end();
    }

    if (anyBeacon) {
        const float spin = timeSeconds * 1.1f;
        constexpr float kBeaconArtSize = 1.8f;  // art content fills 66% of the canvas

        // Final art: one untinted texture per weapon, spun around its centre.
        for (int w = 0; w < gameplay::kWeaponCount; ++w) {
            if (!pickupBeaconArt_[static_cast<std::size_t>(w)]) {
                continue;
            }
            const auto type = static_cast<gameplay::WeaponType>(w);
            bool anyForWeapon = false;
            for (const gameplay::Pickup& pickup : pickups) {
                if (pickup.alive && pickup.type == gameplay::PickupType::WeaponBeacon &&
                    pickup.weapon == type) {
                    anyForWeapon = true;
                    break;
                }
            }
            if (!anyForWeapon) {
                continue;
            }
            batch_.begin(renderer::Renderer::kWorldView, shaders,
                         pickupBeaconTextures_[static_cast<std::size_t>(w)],
                         renderer::BlendMode::Alpha);
            for (const gameplay::Pickup& pickup : pickups) {
                if (!pickup.alive || pickup.type != gameplay::PickupType::WeaponBeacon ||
                    pickup.weapon != type) {
                    continue;
                }
                renderer::SpriteDraw sprite;
                sprite.position = pickup.position;
                sprite.size = glm::vec2(kBeaconArtSize, kBeaconArtSize);
                sprite.rotation = spin + pickup.phase;
                sprite.color = renderer::packRgba(255, 255, 255, 250);
                sprite.depth = 0.03f;
                const gameplay::WeaponDef& def = session_.config().weapons.forType(type);
                sprite.fx.emissive = 0.40f;
                sprite.fx.pulse = 0.25f;
                sprite.fx.rimStrength = 0.60f;
                sprite.fx.rimColor = rgbFrom(def.accent);
                batch_.draw(sprite);
            }
            batch_.end();
        }

        // Procedural stand-ins for any weapon whose beacon art has not been delivered.
        const auto usesStandIn = [this](const gameplay::Pickup& pickup) {
            return pickup.alive && pickup.type == gameplay::PickupType::WeaponBeacon &&
                   !pickupBeaconArt_[static_cast<std::size_t>(pickup.weapon)];
        };
        bool anyStandIn = false;
        for (const gameplay::Pickup& pickup : pickups) {
            if (usesStandIn(pickup)) {
                anyStandIn = true;
                break;
            }
        }
        if (anyStandIn) {
            batch_.begin(renderer::Renderer::kWorldView, shaders, pickupBeaconTexture_,
                         renderer::BlendMode::Alpha);
            for (const gameplay::Pickup& pickup : pickups) {
                if (!usesStandIn(pickup)) {
                    continue;
                }
                const gameplay::WeaponDef& def =
                    session_.config().weapons.forType(pickup.weapon);
                renderer::SpriteDraw sprite;
                sprite.position = pickup.position;
                sprite.size = glm::vec2(1.6f, 1.6f);
                sprite.rotation = spin + pickup.phase;
                sprite.color = rgbFrom(def.box, 250);
                sprite.depth = 0.03f;
                batch_.draw(sprite);
            }
            batch_.end();

            batch_.begin(renderer::Renderer::kWorldView, shaders, pickupRibbonTexture_,
                         renderer::BlendMode::Alpha);
            for (const gameplay::Pickup& pickup : pickups) {
                if (!usesStandIn(pickup)) {
                    continue;
                }
                const gameplay::WeaponDef& def =
                    session_.config().weapons.forType(pickup.weapon);
                renderer::SpriteDraw sprite;
                sprite.position = pickup.position;
                sprite.size = glm::vec2(1.6f, 1.6f);
                sprite.rotation = spin + pickup.phase;
                sprite.color = rgbFrom(def.ribbon, 250);
                sprite.depth = 0.032f;
                batch_.draw(sprite);
            }
            batch_.end();
        }
    }
}

void GameScene::drawPickupGlows(float timeSeconds) {
    for (const gameplay::Pickup& pickup : session_.pickups().pickups()) {
        if (!pickup.alive) {
            continue;
        }
        const float pulse = 0.75f + 0.25f * std::sin(timeSeconds * 5.0f + pickup.phase);
        if (pickup.type == gameplay::PickupType::StarCore) {
            renderer::SpriteDraw glow;
            glow.position = pickup.position;
            glow.size = glm::vec2(2.7f * pulse, 2.7f * pulse);
            glow.color = renderer::packRgba(150, 225, 255,
                                            static_cast<std::uint8_t>(105.0f * pulse));
            glow.depth = 0.02f;
            batch_.draw(glow);

            // Three orbiting motes (gold, cyan, white), 120 degrees apart. The
            // delivered sprite bakes the motes into the texture, so they are
            // only simulated for the procedural stand-in.
            if (!pickupCoreArt_) {
                const float baseAngle = timeSeconds * 2.4f + pickup.phase;
                const std::uint32_t moteColors[3] = {
                    renderer::packRgba(255, 214, 110, 255),
                    renderer::packRgba(150, 225, 255, 255),
                    renderer::packRgba(255, 255, 255, 255)};
                for (int mote = 0; mote < 3; ++mote) {
                    const float angle =
                        baseAngle + static_cast<float>(mote) * 2.0943951f;
                    renderer::SpriteDraw dot;
                    dot.position =
                        pickup.position + glm::vec2(std::cos(angle), std::sin(angle)) * 0.64f;
                    dot.size = glm::vec2(0.48f, 0.48f);
                    dot.color = moteColors[mote];
                    dot.depth = 0.035f;
                    batch_.draw(dot);
                }
            }

            if (pickup.owner >= 0) {
                // Relief drops wear the owner's engine colour so ownership reads.
                const PlayerVisuals visuals = visualsFor(pickup.owner);
                renderer::SpriteDraw aura;
                aura.position = pickup.position;
                aura.size = glm::vec2(3.1f, 3.1f);
                aura.color = renderer::packRgba(
                    visuals.r, visuals.g, visuals.b,
                    static_cast<std::uint8_t>(60.0f + 45.0f * pulse));
                aura.depth = 0.015f;
                batch_.draw(aura);
            }
        } else {
            const gameplay::WeaponDef& def =
                session_.config().weapons.forType(pickup.weapon);
            renderer::SpriteDraw glow;
            glow.position = pickup.position;
            glow.size = glm::vec2(2.6f * pulse, 2.6f * pulse);
            glow.color = rgbFrom(def.accent, static_cast<std::uint8_t>(100.0f * pulse));
            glow.depth = 0.02f;
            batch_.draw(glow);
        }
    }
}

void GameScene::render(const renderer::ShaderHandles& shaders, const renderer::Camera2D& camera,
                       float timeSeconds) {
    if (!ready_) {
        return;
    }
    batch_.setTimeSeconds(timeSeconds);

    background_.render(renderer::Renderer::kBackgroundView, shaders, timeSeconds, camera.aspect(),
                       1.0f, 1.0f);

    // Player ships: ONLY the real 3D Raptor mesh (depth-tested, banked and
    // pitched from velocity, six FX clips looped together). There is no 2D
    // sprite or procedural fallback: if the model failed to load, nothing is
    // drawn for the ship and loadShipModel() has already logged the reason.
    if (shipMeshReady_) {
        for (int index = 0; index < session_.playerCount(); ++index) {
            const gameplay::Player& player = session_.player(index);
            if (player.isAlive()) {
                drawShipMesh(shaders, player, timeSeconds);
            }
        }
    }

    // Pickups (alpha blended, above ships and enemies).
    drawPickups(shaders, timeSeconds);

    // Environmental hazards: rock sprites plus additive heat fissures.
    drawHazards(shaders, timeSeconds);

    // Enemies, grouped per archetype texture.
    drawEnemies(shaders, timeSeconds);

    // Optional Keldrax Sentry: armoured body, rotating plate and exposed core.
    drawSentinels(shaders, timeSeconds);

    // Bonus courier (Orivyn Relay): skiff, cargo glow, hull separation and the
    // world-space target marker / health strip.
    drawCourier(shaders, timeSeconds);

    // Additive glow layer: shield/overdrive halos, pickup glows, enemy hit
    // flashes, soft halos behind enemy eggs and procedural projectile fallbacks.
    batch_.begin(renderer::Renderer::kWorldView, shaders, glowTexture_,
                 renderer::BlendMode::Additive);
    for (int index = 0; index < session_.playerCount(); ++index) {
        drawAdditiveEffects(session_.player(index), timeSeconds);
    }
    drawPickupGlows(timeSeconds);
    for (const gameplay::Enemy& enemy : session_.enemies().enemies()) {
        if (!enemy.alive || enemy.hitFlash <= 0.0f) {
            continue;
        }
        renderer::SpriteDraw flash;
        flash.position = enemy.position;
        const bool art = enemyArt_[static_cast<std::size_t>(enemy.archetype)];
        const float size = enemyDrawSize(enemy.archetype, art) * 1.5f;
        flash.size = {size, size};
        const float strength = std::clamp(enemy.hitFlash / 0.12f, 0.0f, 1.0f);
        flash.color =
            renderer::packRgba(255, 255, 255, static_cast<std::uint8_t>(200.0f * strength));
        flash.depth = 0.04f;
        batch_.draw(flash);
    }
    for (const gameplay::Hazard& hazard : session_.hazards().hazards()) {
        if (!hazard.alive || hazard.hitFlash <= 0.0f) {
            continue;
        }
        renderer::SpriteDraw flash;
        flash.position = hazard.position;
        const float size = hazard.visualDiameter * 1.45f;
        flash.size = {size, size};
        const float strength = std::clamp(hazard.hitFlash / 0.12f, 0.0f, 1.0f);
        flash.color =
            renderer::packRgba(255, 255, 255, static_cast<std::uint8_t>(190.0f * strength));
        flash.depth = 0.04f;
        batch_.draw(flash);
    }
    for (const gameplay::EnemyShot& shot : session_.enemyShots().shots()) {
        if (!shot.alive) {
            continue;
        }
        // Soft accent halo behind the egg/bolt so the projectile feeds the bloom
        // chain. Courier bolts carry their own pink accent (archetype 3).
        std::uint32_t accent = 0;
        if (shot.archetype == gameplay::kCourierShotArchetype) {
            accent = renderer::packRgba(255, 123, 174, 255);
        } else if (shot.archetype < gameplay::kEnemyArchetypeCount &&
                   enemyEggArt_[static_cast<std::size_t>(shot.archetype)]) {
            accent = enemyRgb(static_cast<gameplay::EnemyArchetype>(shot.archetype));
        } else {
            continue;
        }
        renderer::SpriteDraw halo;
        halo.position = shot.position;
        halo.size = {1.15f, 1.15f};
        halo.color = renderer::packRgba(static_cast<std::uint8_t>((accent >> 0) & 0xFFu),
                                        static_cast<std::uint8_t>((accent >> 8) & 0xFFu),
                                        static_cast<std::uint8_t>((accent >> 16) & 0xFFu), 90);
        halo.depth = 0.065f;
        batch_.draw(halo);
    }
    for (const gameplay::Projectile& projectile : session_.projectiles().projectiles()) {
        if (!projectile.alive ||
            playerBoltArt_[static_cast<std::size_t>(std::clamp(projectile.owner, 0, 1))]) {
            continue;
        }
        // Procedural fallback for players whose bolt art is missing; the outer
        // bolt uses the same weapon accent colour as the art path.
        const int ownerSlot = std::clamp(projectile.owner, 0, 1);
        const gameplay::WeaponDef& fallbackDef =
            session_.config().weapons.forType(session_.player(ownerSlot).weapon().type);
        glm::vec2 boltSize{0.6f, 1.35f};
        glm::vec2 coreSize{0.28f, 0.7f};
        switch (static_cast<gameplay::ShotVisual>(projectile.visual)) {
            case gameplay::ShotVisual::Bolt:
                break;
            case gameplay::ShotVisual::Heavy:
                boltSize = {1.15f, 1.9f};
                coreSize = {0.55f, 1.0f};
                break;
            case gameplay::ShotVisual::Lance:
                boltSize = {0.36f, 2.4f};
                coreSize = {0.16f, 1.4f};
                break;
            case gameplay::ShotVisual::Mortar:
                boltSize = {0.95f, 0.95f};
                coreSize = {0.5f, 0.5f};
                break;
            case gameplay::ShotVisual::Arc:
                boltSize = {0.5f, 0.95f};
                coreSize = {0.24f, 0.5f};
                break;
        }
        const float rotation =
            std::atan2(projectile.velocity.y, projectile.velocity.x) - kPi * 0.5f;

        renderer::SpriteDraw bolt;
        bolt.position = projectile.position;
        bolt.size = boltSize;
        bolt.rotation = rotation;
        bolt.color = rgbFrom(fallbackDef.accent, 235);
        bolt.depth = 0.05f;
        batch_.draw(bolt);

        renderer::SpriteDraw core;
        core.position = projectile.position;
        core.size = coreSize;
        core.rotation = rotation;
        core.color = renderer::packRgba(255, 255, 255, 220);
        core.depth = 0.06f;
        batch_.draw(core);
    }
    batch_.end();

    // Enemy shots (delivered egg art, alpha blended) and player bolt art (additive).
    drawEnemyShots(shaders);
    drawPlayerBolts(shaders);

    particles_.render(batch_, renderer::Renderer::kWorldView, shaders, glowTexture_,
                      renderer::BlendMode::Additive);

    drawHud(shaders, camera);
}

void GameScene::drawHud(const renderer::ShaderHandles& shaders, const renderer::Camera2D& camera) {
    if (localization_ == nullptr || !hudText_.isReady()) {
        return;
    }
    localization::Localization& loc = *localization_;
    const localization::Direction direction = loc.direction();
    const bool rtl = direction == localization::Direction::Rtl;
    const float pixelsPerWorldUnit = 1.0f / camera.worldPerPixel().x;
    // Resolution-aware glyph atlas: rasterize at the scene target's density
    // before any layout math reads shaper().lineHeight(), so the HUD keeps its
    // world-space size and stays sharp at 1080p, 2K, 4K and any render scale.
    hudText_.setPixelsPerWorldUnit(pixelsPerWorldUnit);
    titleText_.setPixelsPerWorldUnit(pixelsPerWorldUnit);

    // Corner anchors stay on the physical left/right edges, while the text
    // extends inward: Start/End are chosen per direction so RTL text never
    // runs off-screen and the HUD mirrors (score at the logical start side).
    const renderer::TextAlign alignLeft =
        rtl ? renderer::TextAlign::End : renderer::TextAlign::Start;
    const renderer::TextAlign alignRight =
        rtl ? renderer::TextAlign::Start : renderer::TextAlign::End;

    constexpr float kLeft = -15.2f;
    constexpr float kRight = 15.2f;
    constexpr float kTop = 8.45f;
    constexpr float kBottom = -8.55f;  // bottom edge of the bottom HUD row
    const std::uint32_t white = renderer::packRgba(235, 245, 255, 255);
    const std::uint32_t dim = renderer::packRgba(150, 185, 220, 220);
    const std::uint32_t p1Color = renderer::packRgba(150, 225, 255, 255);
    const std::uint32_t p2Color = renderer::packRgba(255, 200, 130, 255);
    const std::uint32_t titleColor = renderer::packRgba(255, 214, 130, 255);
    constexpr float kTextDepth = 0.2f;

    const auto drawText = [&](renderer::TextRenderer& renderer, const std::string& text,
                              const glm::vec2& anchor, renderer::TextAlign align,
                              std::uint32_t color) {
        const localization::ShapedText shaped = renderer.layout(text, direction);
        renderer.draw(batch_, shaders, renderer::Renderer::kWorldView, shaped, anchor, align, color,
                      kTextDepth, pixelsPerWorldUnit);
    };

    // Row 1: score at the logical start corner, wave centered, lives at the
    // logical end corner.
    const std::string scoreLine =
        std::string(loc.translate("HUD_SCORE")) + ": " + std::to_string(session_.score());
    if (rtl) {
        drawText(hudText_, scoreLine, {kRight, kTop}, alignRight, white);
    } else {
        drawText(hudText_, scoreLine, {kLeft, kTop}, alignLeft, white);
    }

    drawText(hudText_, loc.format("HUD_WAVE", {{"number", std::to_string(session_.wave())}}),
             {0.0f, kTop}, renderer::TextAlign::Center, white);

    const std::string livesLine =
        std::string(loc.translate("HUD_LIVES")) + ": " + std::to_string(session_.lives());
    if (rtl) {
        drawText(hudText_, livesLine, {kLeft, kTop}, alignLeft, white);
    } else {
        drawText(hudText_, livesLine, {kRight, kTop}, alignRight, white);
    }

    // Row 2: independent per-player state (health/shield, respawn countdown,
    // overdrive) under each player's side of the HUD.
    const float lineStep = hudText_.shaper().lineHeight() / pixelsPerWorldUnit;
    const float rowTwo = kTop - lineStep * 1.15f;
    const float rowThree = rowTwo - lineStep * 1.05f;
    // Text anchors mark the top edge of a block, so the bottom row starts one
    // line height above the bottom margin to avoid clipping.
    const float bottomRow = kBottom + lineStep;
    for (int index = 0; index < session_.playerCount(); ++index) {
        const gameplay::Player& player = session_.player(index);
        std::string label =
            std::string(loc.translate(index == 0 ? "HUD_PLAYER_ONE" : "HUD_PLAYER_TWO"));
        std::string weaponLabel;
        if (player.state() == gameplay::PlayerLifeState::Defeated) {
            label += "  ";
            label += loc.translate("HUD_DEFEATED");
        } else if (player.state() == gameplay::PlayerLifeState::Respawning) {
            char seconds[16];
            std::snprintf(seconds, sizeof(seconds), "%.1f",
                          std::max(0.0f, player.respawnTimer()));
            label += "  ";
            label += loc.format("HUD_RESPAWN", {{"seconds", seconds}});
        } else {
            label += "  ";
            label += loc.translate("HUD_HP");
            label += " ";
            label += std::to_string(player.health());
            label += "  ";
            label += loc.translate("HUD_SHIELD");
            label += " ";
            label += std::to_string(player.shield());
            if (player.isOverdriveActive()) {
                label += " \xE2\x80\xA2 ";
                label += loc.translate("HUD_OVERDRIVE");
            }
            // Row 3: weapon name, power level and overheat state.
            const gameplay::WeaponDef& def =
                session_.config().weapons.forType(player.weapon().type);
            weaponLabel = loc.translate(def.nameKey);
            weaponLabel += "  ";
            weaponLabel += loc.format("HUD_POWER", {{"level", std::to_string(player.weapon().level)},
                                                   {"max", std::to_string(def.maxLevel())}});
            if (player.isOverheated()) {
                weaponLabel += " \xE2\x80\xA2 ";
                weaponLabel += loc.translate("HUD_OVERHEAT");
            }
        }
        const std::uint32_t color = index == 0 ? p1Color : p2Color;
        const bool onStartSide = (index == 0) != rtl;
        if (onStartSide) {
            drawText(hudText_, label, {kLeft, rowTwo}, alignLeft, color);
            if (!weaponLabel.empty()) {
                drawText(hudText_, weaponLabel, {kLeft, rowThree}, alignLeft,
                         player.isOverheated() ? renderer::packRgba(255, 130, 110, 255) : dim);
            }
        } else {
            drawText(hudText_, label, {kRight, rowTwo}, alignRight, color);
            if (!weaponLabel.empty()) {
                drawText(hudText_, weaponLabel, {kRight, rowThree}, alignRight,
                         player.isOverheated() ? renderer::packRgba(255, 130, 110, 255) : dim);
            }
        }
    }

    // Bottom: locale hint + current language name at the logical start side.
    // (The mixed-script shaping sample lives in the DemoScene menu only; the
    // in-game HUD shows real gameplay values.)
    const std::string hintLine = std::string(loc.translate("HUD_LOCALE_HINT")) + " \xE2\x80\xA2 " +
                                 std::string(loc.translate("LANGUAGE_NAME"));
    if (rtl) {
        drawText(hudText_, hintLine, {kRight, bottomRow}, alignRight, dim);
    } else {
        drawText(hudText_, hintLine, {kLeft, bottomRow}, alignLeft, dim);
    }

    // Bonus encounter HUD (Phase 6d-2B). Courier: entity label and escape
    // countdown under the skiff (the brackets and health strip above it are
    // drawn in world space by drawCourier; the countdown turns amber and pulses
    // in the final 3 s warning). Drift Cache: encounter label and seconds
    // remaining under the wave row.
    const gameplay::Courier& courier = session_.courier();
    if (courier.alive && courier.targetable && !courier.resolved && hudText_.isReady()) {
        const float hy = courier.visualHeight * 0.60f;
        const bool warning = courier.state == gameplay::CourierState::EscapeWarning;
        const float remaining = std::max(0.0f, courier.escapeDeadline - courier.elapsed);
        char seconds[16];
        std::snprintf(seconds, sizeof(seconds), "%.1f", remaining);
        const float labelY = courier.position.y - hy - 0.30f;
        drawText(hudText_, std::string(loc.translate("ENEMY_COURIER")),
                 {courier.position.x, labelY}, renderer::TextAlign::Center,
                 renderer::packRgba(255, 196, 222, 235));
        const std::uint32_t countdownBase = warning
                                                ? renderer::packRgba(255, 170, 96, 255)
                                                : renderer::packRgba(255, 214, 232, 255);
        const float pulse = warning
                                ? std::clamp(0.55f + 0.45f * std::sin(courier.elapsed * 14.0f),
                                             0.35f, 1.0f)
                                : 1.0f;
        const std::uint32_t countdownColor =
            (countdownBase & 0x00FFFFFFu) |
            (static_cast<std::uint32_t>(pulse * 255.0f) << 24);
        drawText(hudText_, loc.format("HUD_COURIER_ESCAPE", {{"seconds", seconds}}),
                 {courier.position.x, labelY - lineStep}, renderer::TextAlign::Center,
                 countdownColor);
    } else if (session_.encounterKind() == gameplay::EncounterKind::SupplyRun &&
               session_.encounterActive() && hudText_.isReady()) {
        char seconds[16];
        std::snprintf(seconds, sizeof(seconds), "%.0f", std::ceil(session_.supplyRunRemaining()));
        drawText(hudText_,
                 std::string(loc.translate("ENCOUNTER_DRIFT_CACHE")) + "  " + seconds + "s",
                 {0.0f, rowTwo}, renderer::TextAlign::Center,
                 renderer::packRgba(150, 230, 255, 235));
    }

    // Keldrax Sentry label (small, under the chassis) plus a brief EXPOSED
    // cue during the one-second venting window. The plate itself is shown on
    // the sprite by drawSentinels, so no separate health bar is needed.
    if (hudText_.isReady()) {
        for (const gameplay::Enemy& enemy : session_.enemies().enemies()) {
            if (!enemy.alive || enemy.archetype != gameplay::EnemyArchetype::Sentinel) {
                continue;
            }
            const float scale = enemy.elite ? 1.12f : 1.0f;
            const float labelY = enemy.position.y - 1.70f * 0.55f * scale - 0.26f;
            drawText(hudText_, std::string(loc.translate("ENEMY_SENTINEL")),
                     {enemy.position.x, labelY}, renderer::TextAlign::Center,
                     renderer::packRgba(150, 235, 248, 220));
            if (enemy.ventRemaining > 0.0f) {
                drawText(hudText_, std::string(loc.translate("HUD_SENTINEL_EXPOSED")),
                         {enemy.position.x, labelY - lineStep}, renderer::TextAlign::Center,
                         renderer::packRgba(255, 214, 140, 235));
            }
        }
    }

    if (session_.isGameOver() && titleText_.isReady()) {
        drawText(titleText_, std::string(loc.translate("GAME_OVER")), {0.0f, 1.4f},
                 renderer::TextAlign::Center, titleColor);
    } else if (session_.waveState() == gameplay::WaveState::Intermission &&
               !session_.isGameOver()) {
        // Wave-clear banner with the shared bonus, shown during the intermission.
        // Text anchors mark the top edge of a block, so the bonus line is placed
        // one title line height below the title anchor to avoid overlap.
        constexpr float kTitleTop = 2.45f;
        const float titleStep = titleText_.isReady()
                                    ? titleText_.shaper().lineHeight() / pixelsPerWorldUnit
                                    : 1.6f;
        const float bonusTop = kTitleTop - titleStep - 0.2f;
        if (titleText_.isReady()) {
            drawText(titleText_, std::string(loc.translate("WAVE_CLEAR")), {0.0f, kTitleTop},
                     renderer::TextAlign::Center, titleColor);
        }
        if (hudText_.isReady()) {
            drawText(hudText_,
                     loc.format("WAVE_CLEAR_BONUS",
                                {{"points", std::to_string(session_.config().wave.clearBonus)}}),
                     {0.0f, bonusTop}, renderer::TextAlign::Center, dim);
        }
    }

    // Encounter banners and contextual toasts (courier and Drift Cache
    // announcements). Big lines use the title face at the top centre; small
    // toasts use the HUD face below them so they never overlap the title.
    if (bannerCount_ > 0 && !session_.isGameOver()) {
        const Banner& banner = banners_[0];
        const float age = banner.duration - banner.remaining;
        const float alpha = std::min(std::clamp(age / 0.16f, 0.0f, 1.0f),
                                     std::clamp(banner.remaining / 0.30f, 0.0f, 1.0f));
        if (alpha > 0.01f && banner.key != nullptr) {
            const std::uint32_t color =
                (banner.rgb & 0x00FFFFFFu) |
                (static_cast<std::uint32_t>(alpha * 255.0f) << 24);
            const std::string text(loc.translate(banner.key));
            if (banner.small || !titleText_.isReady()) {
                if (hudText_.isReady()) {
                    drawText(hudText_, text, {0.0f, 4.35f}, renderer::TextAlign::Center, color);
                }
            } else {
                drawText(titleText_, text, {0.0f, 6.30f}, renderer::TextAlign::Center, color);
            }
        }
    }
}

}  // namespace cw::app
