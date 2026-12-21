#include "gameplay/Player.h"

#include <algorithm>
#include <cmath>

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

    equipWeapon(config.weapons.starterDef());
    heatCoolPerSecond_ = t.heatCoolPerSecond;
    overheatDuration_ = t.overheatDuration;
    resetHeat();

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
    if (overheated_) {
        overheatTimer_ = std::max(0.0f, overheatTimer_ - dt);
        if (overheatTimer_ <= 0.0f) {
            overheated_ = false;
            heat_ = 0.0f;
        }
    } else if (heat_ > 0.0f) {
        heat_ = std::max(0.0f, heat_ - heatCoolPerSecond_ * dt);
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

bool Player::consumeFire() noexcept {
    fireCooldown_ = effectiveFireInterval();
    muzzleFlashTime_ = 0.07f;
    ++shotsFired_;
    heat_ = std::min(1.0f, heat_ + heatPerShot_);
    if (heat_ >= 1.0f && !overheated_) {
        overheated_ = true;
        overheatTimer_ = overheatDuration_;
        return true;
    }
    return false;
}

void Player::refreshWeaponStats(const WeaponDef& def) noexcept {
    weapon_.type = def.type;
    weapon_.damage = def.baseDamage;
    weapon_.fireInterval = def.fireInterval;
    weapon_.projectileSpeed = def.projectileSpeed;
    heatPerShot_ = def.heatPerShot;
}

void Player::equipWeapon(const WeaponDef& def) noexcept {
    weapon_.type = def.type;
    weapon_.level = 0;
    refreshWeaponStats(def);
}

bool Player::upgradeWeapon(const WeaponDef& def, int maxLevel) noexcept {
    const int cap = std::min(maxLevel, def.maxLevel());
    const int level = std::clamp(weapon_.level, 0, cap);
    const bool raised = level < cap;
    weapon_.level = raised ? level + 1 : cap;
    refreshWeaponStats(def);
    return raised;
}

void Player::applyDeathPenalty(const WeaponDef& def, int maxLevel, float highThresholdFraction,
                               int highLoss) noexcept {
    const int cap = std::min(maxLevel, def.maxLevel());
    const int level = std::clamp(weapon_.level, 0, cap);
    const int threshold =
        static_cast<int>(std::floor(static_cast<float>(cap) * highThresholdFraction));
    if (level > threshold) {
        weapon_.level = std::max(0, level - std::max(0, highLoss));
    } else {
        weapon_.level = level / 2;
    }
    refreshWeaponStats(def);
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
    resetHeat();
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
    resetHeat();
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
    resetHeat();
}

}  // namespace cw::gameplay
