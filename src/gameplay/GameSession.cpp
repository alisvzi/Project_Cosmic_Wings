#include "gameplay/GameSession.h"

#include <algorithm>
#include <cmath>

namespace cw::gameplay {

void GameSession::initialize(const GameplayConfig& config, int playerCount) {
    config_ = config;
    playerCount_ = std::clamp(playerCount, 1, kMaxPlayers);
    projectiles_.initialize(static_cast<std::uint32_t>(config_.tuning.projectilePoolCapacity));
    reset();
}

void GameSession::reset() {
    lives_ = config_.rules.sharedLives;
    score_ = 0;
    state_ = SessionState::Playing;
    tickCount_ = 0;
    projectiles_.clear();

    for (int index = 0; index < kMaxPlayers; ++index) {
        if (index < playerCount_) {
            players_[static_cast<std::size_t>(index)].reset(
                index, config_, spawnFor(index), config_.rules.initialInvulnerability);
        } else {
            players_[static_cast<std::size_t>(index)].markDefeated();
        }
    }
}

glm::vec2 GameSession::spawnFor(int index) const noexcept {
    return index == 0 ? config_.tuning.spawnP1 : config_.tuning.spawnP2;
}

const Player& GameSession::player(int index) const noexcept {
    return players_[static_cast<std::size_t>(
        index >= 0 && index < kMaxPlayers ? index : 0)];
}

Player& GameSession::player(int index) noexcept {
    return players_[static_cast<std::size_t>(
        index >= 0 && index < kMaxPlayers ? index : 0)];
}

void GameSession::awardScore(int points, int playerIndex) noexcept {
    if (points <= 0) {
        return;
    }
    score_ += points;
    if (config_.rules.trackContributions && playerIndex >= 0 && playerIndex < playerCount_) {
        players_[static_cast<std::size_t>(playerIndex)].addScoreContribution(points);
    }
}

bool GameSession::allPlayersDefeated() const noexcept {
    for (int index = 0; index < playerCount_; ++index) {
        if (players_[static_cast<std::size_t>(index)].state() != PlayerLifeState::Defeated) {
            return false;
        }
    }
    return true;
}

void GameSession::damagePlayer(int playerIndex, int amount) noexcept {
    if (state_ != SessionState::Playing || playerIndex < 0 || playerIndex >= playerCount_) {
        return;
    }
    Player& ship = players_[static_cast<std::size_t>(playerIndex)];
    if (!ship.takeDamage(amount)) {
        return;
    }

    // The ship was destroyed: consume one shared life.
    if (lives_ > 0) {
        --lives_;
    }
    if (lives_ > 0) {
        ship.beginRespawn(config_.rules.respawnDelay);
    } else {
        ship.markDefeated();
    }

    if (allPlayersDefeated()) {
        state_ = SessionState::GameOver;
    }
}

void GameSession::updatePlayer(int index, const input::PlayerInput& intent, float dt) {
    Player& ship = players_[static_cast<std::size_t>(index)];

    if (ship.state() == PlayerLifeState::Defeated) {
        return;
    }

    ship.tick(dt);

    if (ship.state() == PlayerLifeState::Respawning) {
        if (ship.isRespawnDue()) {
            ship.respawn(spawnFor(index), config_.rules.respawnInvulnerability);
        }
        return;
    }

    ship.applyMovement(intent.move, dt, config_.tuning);

    if (intent.specialPressed || (intent.special && ship.canActivateSpecial())) {
        ship.tryActivateSpecial();
    }

    if (intent.fire && ship.canFire()) {
        ship.consumeFire();

        Projectile shot;
        shot.position = ship.position() + glm::vec2(0.0f, 0.85f);
        shot.velocity = glm::vec2(0.0f, ship.weapon().projectileSpeed);
        shot.radius = config_.tuning.projectileRadius;
        shot.lifetime = config_.tuning.projectileLifetime;
        shot.damage = static_cast<int>(std::lround(ship.currentDamage()));
        shot.owner = index;
        projectiles_.spawn(shot);
    }
}

void GameSession::update(float dt, const std::array<input::PlayerInput, kMaxPlayers>& inputs) {
    if (state_ != SessionState::Playing || dt <= 0.0f) {
        return;
    }
    dt = std::min(dt, 0.1f);

    for (int index = 0; index < playerCount_; ++index) {
        updatePlayer(index, inputs[static_cast<std::size_t>(index)], dt);
    }

    projectiles_.update(dt, config_.tuning.playfieldHalfExtents);
    ++tickCount_;
}

}  // namespace cw::gameplay
