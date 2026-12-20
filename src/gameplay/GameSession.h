#pragma once

#include "gameplay/GameplayConfig.h"
#include "gameplay/Player.h"
#include "gameplay/ProjectilePool.h"
#include "input/InputTypes.h"

#include <array>
#include <cstdint>

namespace cw::gameplay {

enum class SessionState {
    Playing,
    GameOver,
};

/// Shared local co-op session: owns both player slots, the shared life pool,
/// the shared score and the projectile pool. One session serves single-player
/// (one active slot) and two-player co-op (both slots) with the same code.
class GameSession final {
public:
    static constexpr int kMaxPlayers = 2;

    GameSession() = default;

    /// Starts a session with `playerCount` (1 or 2) active ships.
    void initialize(const GameplayConfig& config, int playerCount);
    /// Restarts the session with the same config and player count.
    void reset();

    /// Advances the simulation by `dt` seconds using resolved per-player
    /// intent. Inactive slots are ignored.
    void update(float dt, const std::array<input::PlayerInput, kMaxPlayers>& inputs);

    /// Adds points to the shared score and optionally to one player's
    /// contribution statistics.
    void awardScore(int points, int playerIndex = -1) noexcept;

    /// Applies damage to one player's ship. A destroying hit consumes one
    /// shared life: the ship respawns after the respawn delay while lives
    /// remain, otherwise it stays defeated; when every active ship is defeated
    /// the session ends. Invulnerable ships ignore damage.
    void damagePlayer(int playerIndex, int amount) noexcept;

    const GameplayConfig& config() const noexcept { return config_; }
    int playerCount() const noexcept { return playerCount_; }
    int lives() const noexcept { return lives_; }
    int score() const noexcept { return score_; }
    SessionState state() const noexcept { return state_; }
    bool isGameOver() const noexcept { return state_ == SessionState::GameOver; }
    std::uint32_t tickCount() const noexcept { return tickCount_; }

    const Player& player(int index) const noexcept;
    Player& player(int index) noexcept;

    const ProjectilePool& projectiles() const noexcept { return projectiles_; }
    ProjectilePool& projectiles() noexcept { return projectiles_; }

    /// Spawn position for a player slot.
    glm::vec2 spawnFor(int index) const noexcept;

private:
    void updatePlayer(int index, const input::PlayerInput& intent, float dt);
    bool allPlayersDefeated() const noexcept;

    GameplayConfig config_{};
    std::array<Player, kMaxPlayers> players_{};
    ProjectilePool projectiles_{};
    int playerCount_ = 1;
    int lives_ = 0;
    int score_ = 0;
    SessionState state_ = SessionState::Playing;
    std::uint32_t tickCount_ = 0;
};

}  // namespace cw::gameplay
