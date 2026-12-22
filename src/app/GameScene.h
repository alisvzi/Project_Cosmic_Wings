#pragma once

#include "assets/GltfAsset.h"
#include "audio/Audio.h"
#include "gameplay/GameSession.h"
#include "input/InputRouter.h"
#include "localization/Localization.h"
#include "renderer/Background.h"
#include "renderer/Camera2D.h"
#include "renderer/MeshRenderer.h"
#include "renderer/ParticleSystem.h"
#include "renderer/ShaderLibrary.h"
#include "renderer/SpriteBatch.h"
#include "renderer/TextRenderer.h"
#include "renderer/Texture.h"

#include <array>
#include <cstdint>
#include <string>

#include <glm/glm.hpp>

namespace cw::app {

/// Playable co-op scene: renders the shared session (up to two ships, enemy
/// formations, player/enemy projectiles, trails, shields, explosions) on top
/// of the procedural space background, plus a localized HUD. Simulation lives
/// entirely in GameSession; text is shaped through localization; sound
/// requests go through the optional audio mixer.
class GameScene final {
public:
    GameScene() = default;
    ~GameScene();

    GameScene(const GameScene&) = delete;
    GameScene& operator=(const GameScene&) = delete;

    /// `localization` and `audio` are borrowed and must outlive the scene
    /// (either may be null to disable HUD text or sound). Text rendering and
    /// audio failures are non-fatal. `startWave` starts the endless loop at
    /// that wave (the `--start-wave` QA option jumps straight to an encounter).
    bool initialize(const renderer::ShaderHandles& shaders, const gameplay::GameplayConfig& config,
                    int playerCount, localization::Localization* localization,
                    audio::AudioMixer* audio = nullptr, std::string* errorOut = nullptr,
                    int startWave = 1);
    void shutdown() noexcept;
    bool isReady() const noexcept { return ready_; }

    /// Advances the session, consumes simulation events for effects/sound and
    /// updates particles.
    void update(float dt, const std::array<input::PlayerInput, input::InputRouter::kMaxPlayers>& inputs,
                float timeSeconds);

    /// Submits background (view 0) and world content (view 1). Renderer must
    /// already have called beginFrame(camera) for this frame.
    void render(const renderer::ShaderHandles& shaders, const renderer::Camera2D& camera,
                float timeSeconds);

    const gameplay::GameSession& session() const noexcept { return session_; }
    gameplay::GameSession& session() noexcept { return session_; }

private:
    struct PlayerFx {
        float trailAccumulator = 0.0f;
        int lastShotsFired = 0;
        bool wasOverdrive = false;
        bool wasAlive = true;
        // Smoothed pseudo-3D orientation of the ship, driven by its velocity
        // (bank = roll when strafing left/right, pitch = nose tilt when moving
        // up/down) so the Raptor banks like a real aircraft.
        float bank = 0.0f;
        float pitch = 0.0f;
    };

    bool createTextures(std::string* errorOut);
    bool loadShipModel();
    void processSessionEvents();
    void emitEffects(float dt);
    void emitBurst(const glm::vec2& position, std::uint32_t rgb, int count, float speedMax,
                   float size, float lifetime);
    void drawShipMesh(const renderer::ShaderHandles& shaders, const gameplay::Player& player,
                      float timeSeconds);
    void drawAdditiveEffects(const gameplay::Player& player, float timeSeconds);
    void drawEnemies(const renderer::ShaderHandles& shaders, float timeSeconds);
    void drawSentinels(const renderer::ShaderHandles& shaders, float timeSeconds);
    void drawEnemyShots(const renderer::ShaderHandles& shaders);
    void drawPlayerBolts(const renderer::ShaderHandles& shaders);
    void drawPickups(const renderer::ShaderHandles& shaders, float timeSeconds);
    void drawPickupGlows(float timeSeconds);
    void drawHazards(const renderer::ShaderHandles& shaders, float timeSeconds);
    void drawCourier(const renderer::ShaderHandles& shaders, float timeSeconds);
    void updateEncounterPresentation(float dt);
    void pushBanner(const char* key, std::uint32_t rgb, float seconds, bool small);
    void drawHud(const renderer::ShaderHandles& shaders, const renderer::Camera2D& camera);

    renderer::Background background_;
    renderer::SpriteBatch batch_;
    renderer::ParticleSystem particles_;
    /// Real 3D player ship (assets/models/player_raptor.glb, authored in
    /// Blender with tools/make_raptor_blender.py). This is the ONLY player
    /// ship renderer: no 2D sprite or procedural stand-in exists. Rendered as
    /// a depth-tested mesh with bank/pitch/yaw from the ship's velocity, its
    /// six looping FX clips sampled together and translucent FX blended.
    assets::GltfAsset shipModel_;
    renderer::MeshRenderer shipMeshRenderer_;
    renderer::Texture shipWhiteTexture_;
    bool shipMeshReady_ = false;
    renderer::Texture enemyDroneTexture_;
    renderer::Texture enemyWeaverTexture_;
    renderer::Texture enemyLancerTexture_;
    renderer::Texture pickupCoreTexture_;
    renderer::Texture pickupBeaconTexture_;
    renderer::Texture pickupRibbonTexture_;
    renderer::Texture glowTexture_;
    /// 1x1 white texture for crisp additive HUD/encounter marker lines (courier
    /// target brackets and health strip); drawn in world space.
    renderer::Texture markerTexture_;
    renderer::TextRenderer hudText_;
    renderer::TextRenderer titleText_;

    localization::Localization* localization_ = nullptr;
    audio::AudioMixer* audio_ = nullptr;
    gameplay::GameSession session_;
    std::array<PlayerFx, gameplay::GameSession::kMaxPlayers> fx_{};
    bool ready_ = false;
    /// True when pickupCoreTexture_ holds the delivered SVG-derived PNG
    /// (assets/art/png/pickup_star_core_64.png) instead of the procedural
    /// stand-in; the sprite carries its own motes and halo in that case.
    bool pickupCoreArt_ = false;
    /// Per-weapon beacon art (assets/art/png/pickup_beacon_<id>_64.png). An
    /// entry with pickupBeaconArt_[w] == false falls back to the procedural
    /// crate + ribbon stand-in drawn from pickupBeaconTexture_/pickupRibbonTexture_.
    std::array<renderer::Texture, gameplay::kWeaponCount> pickupBeaconTextures_;
    std::array<bool, gameplay::kWeaponCount> pickupBeaconArt_{};

    /// True when the enemy texture for that archetype is the delivered PNG
    /// (enemy_drone / enemy_weaver / enemy_lancer) instead of the procedural stand-in.
    std::array<bool, gameplay::kEnemyArchetypeCount> enemyArt_{};
    /// Whole-sprite lamp maps per enemy archetype (<stem>_lamps_512.png).
    std::array<renderer::Texture, gameplay::kEnemyArchetypeCount> enemyLampTextures_;
    std::array<bool, gameplay::kEnemyArchetypeCount> enemyLampArt_{};

    /// Derived animation layers of the delivered enemy sprites (full-canvas
    /// 512x512 splits of the source SVG, generated by tools/derive_enemy_layers.py
    /// and rasterized to assets/art/png/<stem>_1024.png). The layers keep the
    /// original paint order - base (tail/backpack/body) -> wing (port wing,
    /// mirrored for the starboard side) -> over (harness/breastplate/launcher/
    /// shoulders) -> head (helmet/visor/beak/comb) - so wings can hinge at the
    /// wing root and the head can rock at the neck while every piece stays
    /// rigid, instead of deforming the whole sprite. `over` is absent on the
    /// Lancer (its folded wings and cannons live in `base`). An incomplete
    /// layer set falls back to the single whole-sprite texture.
    struct EnemyLayers {
        renderer::Texture base;
        renderer::Texture wing;
        renderer::Texture over;
        renderer::Texture head;
        bool hasBase = false;
        bool hasWing = false;
        bool hasOver = false;
        bool hasHead = false;
        /// Lamp maps matching each layer (<layer stem>_lamps_512.png); missing
        /// maps simply keep the layer on the luma-based emissive fallback.
        renderer::Texture baseLamp;
        renderer::Texture wingLamp;
        renderer::Texture overLamp;
        renderer::Texture headLamp;
        bool hasBaseLamp = false;
        bool hasWingLamp = false;
        bool hasOverLamp = false;
        bool hasHeadLamp = false;
    };
    std::array<EnemyLayers, gameplay::kEnemyArchetypeCount> enemyLayers_{};
    /// Player bolt art per player slot (cyan / amber, 64 px canvas at 2x).
    std::array<renderer::Texture, 2> playerBoltTextures_;
    std::array<bool, 2> playerBoltArt_{};
    /// Enemy shot art per archetype (orange / green / purple egg, 128 px at 2x).
    std::array<renderer::Texture, gameplay::kEnemyArchetypeCount> enemyEggTextures_;
    std::array<bool, gameplay::kEnemyArchetypeCount> enemyEggArt_{};

    /// Keldrax Sentry art (Phase 6d-2C): mechanical base, independently
    /// rotating armour plate overlay, exposed-core overlay during venting and
    /// the cyan bolt. Missing art simply skips that drawing pass.
    renderer::Texture sentinelTexture_;
    renderer::Texture sentinelArmorTexture_;
    renderer::Texture sentinelExposedTexture_;
    renderer::Texture sentinelBoltTexture_;
    bool sentinelArt_ = false;
    bool sentinelArmorArt_ = false;
    bool sentinelExposedArt_ = false;
    bool sentinelBoltArt_ = false;

    /// Environmental hazard art per size (Big/Small/Fragment, index = HazardSize):
    /// delivered asteroid sprites (enemy_asteroid_*_1024.png) and their
    /// temperature heat overlays (fx_asteroid_heat_*_1024.png, drawn additively).
    std::array<renderer::Texture, gameplay::kHazardSizeCount> hazardTextures_;
    std::array<bool, gameplay::kHazardSizeCount> hazardArt_{};
    std::array<renderer::Texture, gameplay::kHazardSizeCount> hazardHeatTextures_;
    std::array<bool, gameplay::kHazardSizeCount> hazardHeatArt_{};

    /// Bonus courier art (Phase 6d-2B): the pink Orivyn Relay skiff, its cyan
    /// cargo cradle overlay (drawn additively as the cargo glow and left intact
    /// during the hull separation), the two curved hull halves for the
    /// destruction presentation, and the pink courier bolt (drawn additively).
    renderer::Texture courierTexture_;
    renderer::Texture courierCradleTexture_;
    renderer::Texture courierHullLeftTexture_;
    renderer::Texture courierHullRightTexture_;
    renderer::Texture courierBoltTexture_;
    bool courierArt_ = false;
    bool courierCradleArt_ = false;
    bool courierHullLeftArt_ = false;
    bool courierHullRightArt_ = false;
    bool courierBoltArt_ = false;

    /// Encounter banner/toast queue (courier and Drift Cache announcements).
    struct Banner {
        const char* key = nullptr;
        std::uint32_t rgb = 0xFFFFFFFFu;
        float duration = 0.0f;
        float remaining = 0.0f;
        bool small = false;
    };
    static constexpr int kMaxBanners = 4;
    std::array<Banner, kMaxBanners> banners_{};
    int bannerCount_ = 0;
    /// Presentation bookkeeping for the Drift Cache announcement and toasts.
    gameplay::EncounterKind lastEncounterKind_ = gameplay::EncounterKind::None;
    int lastSharedBeacons_ = 0;
    int lastSharedCores_ = 0;
};

}  // namespace cw::app
