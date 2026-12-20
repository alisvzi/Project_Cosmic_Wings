#pragma once

#include "gameplay/GameSession.h"
#include "input/InputRouter.h"
#include "renderer/Background.h"
#include "renderer/ParticleSystem.h"
#include "renderer/ShaderLibrary.h"
#include "renderer/SpriteBatch.h"
#include "renderer/Texture.h"

#include <array>
#include <string>

namespace cw::app {

/// Phase 3 playable scene: renders the shared co-op session (up to two ships,
/// their projectiles, engine trails, shield/overdrive feedback) on top of the
/// procedural space background. Simulation lives entirely in GameSession.
class GameScene final {
public:
    GameScene() = default;
    ~GameScene();

    GameScene(const GameScene&) = delete;
    GameScene& operator=(const GameScene&) = delete;

    bool initialize(const renderer::ShaderHandles& shaders, const gameplay::GameplayConfig& config,
                    int playerCount, std::string* errorOut = nullptr);
    void shutdown() noexcept;
    bool isReady() const noexcept { return ready_; }

    /// Advances the session and spawns visual effects for new events.
    void update(float dt, const std::array<input::PlayerInput, input::InputRouter::kMaxPlayers>& inputs,
                float timeSeconds);

    /// Submits background (view 0) and world content (view 1). Renderer must
    /// already have called beginFrame(camera) for this frame.
    void render(const renderer::ShaderHandles& shaders, float timeSeconds, float aspect);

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

    renderer::Background background_;
    renderer::SpriteBatch batch_;
    renderer::ParticleSystem particles_;
    renderer::Texture shipTexture_;
    renderer::Texture glowTexture_;

    gameplay::GameSession session_;
    std::array<PlayerFx, gameplay::GameSession::kMaxPlayers> fx_{};
    bool ready_ = false;
};

}  // namespace cw::app
