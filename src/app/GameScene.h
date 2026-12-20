#pragma once

#include "gameplay/GameSession.h"
#include "input/InputRouter.h"
#include "localization/Localization.h"
#include "renderer/Background.h"
#include "renderer/Camera2D.h"
#include "renderer/ParticleSystem.h"
#include "renderer/ShaderLibrary.h"
#include "renderer/SpriteBatch.h"
#include "renderer/TextRenderer.h"
#include "renderer/Texture.h"

#include <array>
#include <string>

namespace cw::app {

/// Playable co-op scene: renders the shared session (up to two ships, their
/// projectiles, engine trails, shield/overdrive feedback) on top of the
/// procedural space background, plus a localized HUD (Phase 4). Simulation
/// lives entirely in GameSession; text is shaped through localization.
class GameScene final {
public:
    GameScene() = default;
    ~GameScene();

    GameScene(const GameScene&) = delete;
    GameScene& operator=(const GameScene&) = delete;

    /// `localization` is borrowed and must outlive the scene (may be null to
    /// disable HUD text). Text rendering failure is non-fatal.
    bool initialize(const renderer::ShaderHandles& shaders, const gameplay::GameplayConfig& config,
                    int playerCount, localization::Localization* localization,
                    std::string* errorOut = nullptr);
    void shutdown() noexcept;
    bool isReady() const noexcept { return ready_; }

    /// Advances the session and spawns visual effects for new events.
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
    };

    bool createTextures(std::string* errorOut);
    void emitEffects(float dt);
    void drawShip(const gameplay::Player& player, float timeSeconds);
    void drawAdditiveEffects(const gameplay::Player& player, float timeSeconds);
    void drawHud(const renderer::ShaderHandles& shaders, const renderer::Camera2D& camera);

    renderer::Background background_;
    renderer::SpriteBatch batch_;
    renderer::ParticleSystem particles_;
    renderer::Texture shipTexture_;
    renderer::Texture glowTexture_;
    renderer::TextRenderer hudText_;
    renderer::TextRenderer titleText_;

    localization::Localization* localization_ = nullptr;
    gameplay::GameSession session_;
    std::array<PlayerFx, gameplay::GameSession::kMaxPlayers> fx_{};
    bool ready_ = false;
};

}  // namespace cw::app
