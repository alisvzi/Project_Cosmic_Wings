#include "app/GameScene.h"

#include "app/AssetPaths.h"
#include "app/ProceduralTextures.h"
#include "core/Log.h"
#include "renderer/Renderer.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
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
                           int playerCount, localization::Localization* localization,
                           std::string* errorOut) {
    if (ready_) {
        return true;
    }
    shutdown();
    (void)shaders;
    localization_ = localization;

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

    // Text is optional: when fonts or the shaping stack are unavailable the
    // scene still runs, only without HUD text.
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
    titleText_.shutdown();
    hudText_.shutdown();
    glowTexture_.destroy();
    shipTexture_.destroy();
    particles_.shutdown();
    batch_.shutdown();
    background_.shutdown();
    localization_ = nullptr;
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

void GameScene::render(const renderer::ShaderHandles& shaders, const renderer::Camera2D& camera,
                       float timeSeconds) {
    if (!ready_) {
        return;
    }

    background_.render(renderer::Renderer::kBackgroundView, shaders, timeSeconds, camera.aspect(),
                       1.0f, 1.0f);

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

    drawText(hudText_, loc.format("HUD_WAVE", {{"number", "1"}}), {0.0f, kTop},
             renderer::TextAlign::Center, white);

    const std::string livesLine =
        std::string(loc.translate("HUD_LIVES")) + ": " + std::to_string(session_.lives());
    if (rtl) {
        drawText(hudText_, livesLine, {kLeft, kTop}, alignLeft, white);
    } else {
        drawText(hudText_, livesLine, {kRight, kTop}, alignRight, white);
    }

    // Row 2: per-player labels (with overdrive state) under their corners.
    const float lineStep = hudText_.shaper().lineHeight() / pixelsPerWorldUnit;
    const float rowTwo = kTop - lineStep * 1.15f;
    // Text anchors mark the top edge of a block, so the bottom row starts one
    // line height above the bottom margin to avoid clipping.
    const float bottomRow = kBottom + lineStep;
    for (int index = 0; index < session_.playerCount(); ++index) {
        const gameplay::Player& player = session_.player(index);
        std::string label = std::string(
            loc.translate(index == 0 ? "HUD_PLAYER_ONE" : "HUD_PLAYER_TWO"));
        if (player.isOverdriveActive()) {
            label += " \xE2\x80\xA2 ";
            label += loc.translate("HUD_OVERDRIVE");
        }
        const std::uint32_t color = index == 0 ? p1Color : p2Color;
        const bool onStartSide = (index == 0) != rtl;
        if (onStartSide) {
            drawText(hudText_, label, {kLeft, rowTwo}, alignLeft, color);
        } else {
            drawText(hudText_, label, {kRight, rowTwo}, alignRight, color);
        }
    }

    // Bottom: locale hint + current language name at the logical start side,
    // and the mixed-script sample line centered.
    const std::string hintLine = std::string(loc.translate("HUD_LOCALE_HINT")) + " \xE2\x80\xA2 " +
                                 std::string(loc.translate("LANGUAGE_NAME"));
    if (rtl) {
        drawText(hudText_, hintLine, {kRight, bottomRow}, alignRight, dim);
    } else {
        drawText(hudText_, hintLine, {kLeft, bottomRow}, alignLeft, dim);
    }
    drawText(hudText_, std::string(loc.translate("HUD_SAMPLE_MIXED")), {0.0f, bottomRow},
             renderer::TextAlign::Center, dim);

    if (session_.isGameOver() && titleText_.isReady()) {
        drawText(titleText_, std::string(loc.translate("GAME_OVER")), {0.0f, 1.4f},
                 renderer::TextAlign::Center, titleColor);
    }
}

}  // namespace cw::app
