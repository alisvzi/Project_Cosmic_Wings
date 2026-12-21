#include "gameplay/Enemy.h"

#include <cmath>

namespace cw::gameplay {

// --- EnemyPool ---------------------------------------------------------------

void EnemyPool::initialize(std::uint32_t capacity) {
    enemies_.assign(capacity, Enemy{});
    activeCount_ = 0;
    cursor_ = 0;
}

void EnemyPool::clear() noexcept {
    for (Enemy& enemy : enemies_) {
        enemy.alive = false;
    }
    activeCount_ = 0;
    cursor_ = 0;
}

int EnemyPool::spawn(const Enemy& prototype) noexcept {
    const std::uint32_t capacity = static_cast<std::uint32_t>(enemies_.size());
    if (capacity == 0 || activeCount_ >= capacity) {
        return -1;
    }
    for (std::uint32_t attempt = 0; attempt < capacity; ++attempt) {
        const std::uint32_t index = (cursor_ + attempt) % capacity;
        Enemy& slot = enemies_[index];
        if (slot.alive) {
            continue;
        }
        slot = prototype;
        slot.alive = true;
        ++activeCount_;
        cursor_ = (index + 1) % capacity;
        return static_cast<int>(index);
    }
    return -1;
}

bool EnemyPool::retire(std::uint32_t index) noexcept {
    if (index >= enemies_.size() || !enemies_[index].alive) {
        return false;
    }
    enemies_[index].alive = false;
    if (activeCount_ > 0) {
        --activeCount_;
    }
    return true;
}

bool EnemyPool::isAlive(std::uint32_t index) const noexcept {
    return index < enemies_.size() && enemies_[index].alive;
}

// --- EnemyShotPool -----------------------------------------------------------

void EnemyShotPool::initialize(std::uint32_t capacity) {
    shots_.assign(capacity, EnemyShot{});
    activeCount_ = 0;
    cursor_ = 0;
}

void EnemyShotPool::clear() noexcept {
    for (EnemyShot& shot : shots_) {
        shot.alive = false;
    }
    activeCount_ = 0;
    cursor_ = 0;
}

bool EnemyShotPool::spawn(const EnemyShot& prototype) noexcept {
    const std::uint32_t capacity = static_cast<std::uint32_t>(shots_.size());
    if (capacity == 0 || activeCount_ >= capacity) {
        return false;
    }
    for (std::uint32_t attempt = 0; attempt < capacity; ++attempt) {
        const std::uint32_t index = (cursor_ + attempt) % capacity;
        EnemyShot& slot = shots_[index];
        if (slot.alive) {
            continue;
        }
        slot = prototype;
        slot.age = 0.0f;
        slot.alive = true;
        ++activeCount_;
        cursor_ = (index + 1) % capacity;
        return true;
    }
    return false;
}

void EnemyShotPool::update(float dt, const glm::vec2& playfieldHalfExtents) noexcept {
    if (dt <= 0.0f) {
        return;
    }
    const float limitX = playfieldHalfExtents.x + 1.5f;
    const float limitY = playfieldHalfExtents.y + 1.5f;

    for (EnemyShot& shot : shots_) {
        if (!shot.alive) {
            continue;
        }
        shot.age += dt;
        shot.position += shot.velocity * dt;
        if (shot.age >= shot.lifetime || std::fabs(shot.position.x) > limitX ||
            std::fabs(shot.position.y) > limitY) {
            shot.alive = false;
            if (activeCount_ > 0) {
                --activeCount_;
            }
        }
    }
}

bool EnemyShotPool::retire(std::uint32_t index) noexcept {
    if (index >= shots_.size() || !shots_[index].alive) {
        return false;
    }
    shots_[index].alive = false;
    if (activeCount_ > 0) {
        --activeCount_;
    }
    return true;
}

}  // namespace cw::gameplay
