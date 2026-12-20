#include "gameplay/Player.h"

#include <algorithm>

namespace cw::gameplay {

void Player::reset(int playerIndex, const GameplayConfig& config, const glm::vec2& spawn,
                   float invulnerabilitySeconds) {
    const GameplayTuning& t = config.tuning;
    index_ = playerIndex;
    position_ = spawn;
    velocity_ = {0.0f, 0.0f};
    state_ = PlayerLifeState::Active;

    maxHealth_ = t.playerMaxHealth;
    health_ = maxHealth_;
    maxShield_ = t.playerMaxShield;
    shield_ = maxShield_;

    weapon_ = WeaponState{};
    weapon_.level = 1;
    weapon_.damage = t.baseProjectileDamage;
    weapon_.fireInterval = t.baseFireInterval;
    weapon_.projectileSpeed = t.baseProjectileSpeed;

    special_ = SpecialState{};
    special_.cooldown = 0.0f;
    special_.cooldownDuration = t.specialCooldown;
    special_.activeTime = 0.0f;
    special_.activeDuration = t.specialDuration;
    overdriveFireRateMultiplier_ = t.overdriveFireRateMultiplier;
    overdriveDamageMultiplier_ = t.overdriveDamageMultiplier;

    fireCooldown_ = 0.0f;
    invulnerableTime_ = std::max(0.0f, invulnerabilitySeconds);
    respawnTimer_ = 0.0f;
    muzzleFlashTime_ = 0.0f;

    shotsFired_ = 0;
    damageDealt_ = 0;
    damageTaken_ = 0;
    pickupsCollected_ = 0;
    scoreContribution_ = 0;
}

void Player::tick(float dt) noexcept {
    if (dt <= 0.0f) {
        return;
    }
    // Cooldowns tick regardless of life state so respawning ships do not
    // resume with stale timers.
    if (fireCooldown_ > 0.0f) {
        fireCooldown_ = std::max(0.0f, fireCooldown_ - dt);
    }
    if (muzzleFlashTime_ > 0.0f) {
        muzzleFlashTime_ = std::max(0.0f, muzzleFlashTime_ - dt);
    }
    if (special_.cooldown > 0.0f) {
        special_.cooldown = std::max(0.0f, special_.cooldown - dt);
    }
    if (special_.activeTime > 0.0f) {
        special_.activeTime = std::max(0.0f, special_.activeTime - dt);
    }

    if (state_ == PlayerLifeState::Active) {
        if (invulnerableTime_ > 0.0f) {
            invulnerableTime_ = std::max(0.0f, invulnerableTime_ - dt);
        }
    } else if (state_ == PlayerLifeState::Respawning) {
        respawnTimer_ -= dt;
        if (respawnTimer_ < 0.0f) {
            respawnTimer_ = 0.0f;
        }
    }
}

void Player::applyMovement(const glm::vec2& move, float dt,
                           const GameplayTuning& tuning) noexcept {
    if (!isAlive() || dt <= 0.0f) {
        velocity_ = {0.0f, 0.0f};
        return;
    }

    glm::vec2 direction = move;
    const float length = glm::length(direction);
    if (length > 1.0f) {
        direction /= length;
    }
    velocity_ = direction * tuning.playerSpeed;
    position_ += velocity_ * dt;

    const float margin = tuning.playfieldMargin;
    const float limitX = std::max(0.0f, tuning.playfieldHalfExtents.x - margin);
    const float limitY = std::max(0.0f, tuning.playfieldHalfExtents.y - margin);
    position_.x = std::clamp(position_.x, -limitX, limitX);
    position_.y = std::clamp(position_.y, -limitY, limitY);
}

void Player::consumeFire() noexcept {
    fireCooldown_ = effectiveFireInterval();
    muzzleFlashTime_ = 0.07f;
    ++shotsFired_;
}

float Player::effectiveFireInterval() const noexcept {
    if (isOverdriveActive()) {
        return weapon_.fireInterval / overdriveFireRateMultiplier_;
    }
    return weapon_.fireInterval;
}

float Player::currentDamage() const noexcept {
    if (isOverdriveActive()) {
        return weapon_.damage * overdriveDamageMultiplier_;
    }
    return weapon_.damage;
}

bool Player::canActivateSpecial() const noexcept {
    return isAlive() && special_.cooldown <= 0.0f && special_.activeTime <= 0.0f;
}

bool Player::tryActivateSpecial() noexcept {
    if (!canActivateSpecial()) {
        return false;
    }
    special_.activeTime = special_.activeDuration;
    special_.cooldown = special_.cooldownDuration;
    return true;
}

bool Player::takeDamage(int amount) noexcept {
    if (!isAlive() || isInvulnerable() || amount <= 0) {
        return false;
    }
    damageTaken_ += amount;

    int remaining = amount;
    if (shield_ > 0) {
        const int absorbed = std::min(shield_, remaining);
        shield_ -= absorbed;
        remaining -= absorbed;
    }
    if (remaining > 0) {
        health_ = std::max(0, health_ - remaining);
    }
    return health_ <= 0;
}

void Player::beginRespawn(float delaySeconds) noexcept {
    state_ = PlayerLifeState::Respawning;
    respawnTimer_ = std::max(0.0f, delaySeconds);
    health_ = 0;
    shield_ = 0;
    velocity_ = {0.0f, 0.0f};
    invulnerableTime_ = 0.0f;
    fireCooldown_ = 0.0f;
    muzzleFlashTime_ = 0.0f;
    special_.activeTime = 0.0f;
}

void Player::respawn(const glm::vec2& spawn, float invulnerabilitySeconds) noexcept {
    state_ = PlayerLifeState::Active;
    position_ = spawn;
    velocity_ = {0.0f, 0.0f};
    health_ = maxHealth_;
    shield_ = maxShield_;
    invulnerableTime_ = std::max(0.0f, invulnerabilitySeconds);
    respawnTimer_ = 0.0f;
    fireCooldown_ = 0.0f;
    muzzleFlashTime_ = 0.0f;
    special_.activeTime = 0.0f;
    special_.cooldown = 0.0f;
}

void Player::markDefeated() noexcept {
    state_ = PlayerLifeState::Defeated;
    health_ = 0;
    shield_ = 0;
    velocity_ = {0.0f, 0.0f};
    invulnerableTime_ = 0.0f;
    fireCooldown_ = 0.0f;
    muzzleFlashTime_ = 0.0f;
    special_.activeTime = 0.0f;
    respawnTimer_ = 0.0f;
}

}  // namespace cw::gameplay
