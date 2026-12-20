#include "app/GameScene.h"

#include "app/ProceduralTextures.h"
#include "core/Log.h"
#include "renderer/Renderer.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace cw::app {
namespace {

constexpr const char* kLogCategory = "game";

constexpr float kShipSize = 2.0f;
constexpr float kPi = 3.14159265358979f;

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

}  // namespace

GameScene::~GameScene() {
    shutdown();
}

bool GameScene::initialize(const renderer::ShaderHandles& shaders, const gameplay::GameplayConfig& config,
                           int playerCount, std::string* errorOut) {
    if (ready_) {
        return true;
    }
    shutdown();
    (void)shaders;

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

    session_.initialize(config, playerCount);
    fx_ = {};
    ready_ = true;
    core::Log::info(kLogCategory, "game scene ready (" + std::to_string(session_.playerCount()) +
                                      " player(s), " + std::to_string(session_.lives()) +
                                      " shared lives)");
    return true;
}

bool GameScene::createTextures(std::string* errorOut) {
    constexpr int kShipSize = 96;
    const std::vector<std::uint8_t> ship = makeShipTexture(kShipSize, kShipSize);
    if (!shipTexture_.createRGBA8(kShipSize, kShipSize, ship.data(), errorOut)) {
        return false;
    }
    constexpr int kGlowSize = 64;
    const std::vector<std::uint8_t> glow = makeGlowTexture(kGlowSize);
    if (!glowTexture_.createRGBA8(kGlowSize, kGlowSize, glow.data(), errorOut)) {
        return false;
    }
    return true;
}

void GameScene::shutdown() noexcept {
    glowTexture_.destroy();
    shipTexture_.destroy();
    particles_.shutdown();
    batch_.shutdown();
    background_.shutdown();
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
    emitEffects(dt);
    particles_.update(dt);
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

void GameScene::drawShip(const gameplay::Player& player, float timeSeconds) {
    if (!player.isAlive()) {
        return;
    }
    const PlayerVisuals visuals = visualsFor(player.index());

    // Invulnerable ships blink gently so protection reads clearly.
    std::uint8_t alpha = 255;
    if (player.isInvulnerable()) {
        const float blink = 0.55f + 0.45f * std::sin(timeSeconds * 22.0f);
        alpha = static_cast<std::uint8_t>(std::clamp(blink, 0.0f, 1.0f) * 255.0f);
    }

    renderer::SpriteDraw sprite;
    sprite.position = player.position();
    sprite.size = glm::vec2(kShipSize, kShipSize);
    sprite.rotation = 0.0f;
    sprite.color = renderer::packRgba(visuals.r, visuals.g, visuals.b, alpha);
    sprite.depth = 0.0f;
    batch_.draw(sprite);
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

void GameScene::render(const renderer::ShaderHandles& shaders, float timeSeconds, float aspect) {
    if (!ready_) {
        return;
    }

    background_.render(renderer::Renderer::kBackgroundView, shaders, timeSeconds, aspect, 1.0f,
                       1.0f);

    // Ships (alpha blended).
    batch_.begin(renderer::Renderer::kWorldView, shaders, shipTexture_,
                 renderer::BlendMode::Alpha);
    for (int index = 0; index < session_.playerCount(); ++index) {
        drawShip(session_.player(index), timeSeconds);
    }
    batch_.end();

    // Shield/overdrive halos and projectiles (additive).
    batch_.begin(renderer::Renderer::kWorldView, shaders, glowTexture_,
                 renderer::BlendMode::Additive);
    for (int index = 0; index < session_.playerCount(); ++index) {
        drawAdditiveEffects(session_.player(index), timeSeconds);
    }
    for (const gameplay::Projectile& projectile : session_.projectiles().projectiles()) {
        if (!projectile.alive) {
            continue;
        }
        const PlayerVisuals visuals = visualsFor(projectile.owner);
        renderer::SpriteDraw bolt;
        bolt.position = projectile.position;
        bolt.size = glm::vec2(0.6f, 1.35f);
        bolt.color = renderer::packRgba(visuals.r, visuals.g, visuals.b, 235);
        bolt.depth = 0.05f;
        batch_.draw(bolt);

        renderer::SpriteDraw core;
        core.position = projectile.position;
        core.size = glm::vec2(0.28f, 0.7f);
        core.color = renderer::packRgba(255, 255, 255, 220);
        core.depth = 0.06f;
        batch_.draw(core);
    }
    batch_.end();

    particles_.render(batch_, renderer::Renderer::kWorldView, shaders, glowTexture_,
                      renderer::BlendMode::Additive);
}

}  // namespace cw::app
