#include "gameplay/ProjectilePool.h"

#include <cmath>

namespace cw::gameplay {

void ProjectilePool::initialize(std::uint32_t capacity) {
    projectiles_.assign(capacity, Projectile{});
    activeCount_ = 0;
    cursor_ = 0;
}

void ProjectilePool::clear() noexcept {
    for (Projectile& projectile : projectiles_) {
        projectile.alive = false;
    }
    activeCount_ = 0;
    cursor_ = 0;
}

bool ProjectilePool::spawn(const Projectile& prototype) noexcept {
    const std::uint32_t capacity = static_cast<std::uint32_t>(projectiles_.size());
    if (capacity == 0 || activeCount_ >= capacity) {
        return false;
    }
    for (std::uint32_t attempt = 0; attempt < capacity; ++attempt) {
        const std::uint32_t index = (cursor_ + attempt) % capacity;
        Projectile& slot = projectiles_[index];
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

void ProjectilePool::update(float dt, const glm::vec2& playfieldHalfExtents) noexcept {
    if (dt <= 0.0f) {
        return;
    }
    const float limitX = playfieldHalfExtents.x + 1.5f;
    const float limitY = playfieldHalfExtents.y + 1.5f;

    for (Projectile& projectile : projectiles_) {
        if (!projectile.alive) {
            continue;
        }
        projectile.age += dt;
        projectile.position += projectile.velocity * dt;
        if (projectile.age >= projectile.lifetime || std::fabs(projectile.position.x) > limitX ||
            std::fabs(projectile.position.y) > limitY) {
            projectile.alive = false;
            if (activeCount_ > 0) {
                --activeCount_;
            }
        }
    }
}

bool ProjectilePool::retire(std::uint32_t index) noexcept {
    if (index >= projectiles_.size() || !projectiles_[index].alive) {
        return false;
    }
    projectiles_[index].alive = false;
    if (activeCount_ > 0) {
        --activeCount_;
    }
    return true;
}

}  // namespace cw::gameplay
