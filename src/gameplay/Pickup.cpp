#include "gameplay/Pickup.h"

#include <algorithm>
#include <cmath>

namespace cw::gameplay {

void PickupPool::initialize(std::uint32_t capacity) {
    pickups_.assign(capacity, Pickup{});
    activeCount_ = 0;
    cursor_ = 0;
}

void PickupPool::clear() noexcept {
    for (Pickup& pickup : pickups_) {
        pickup.alive = false;
    }
    activeCount_ = 0;
    cursor_ = 0;
}

int PickupPool::spawn(const Pickup& prototype) noexcept {
    const std::uint32_t capacity = static_cast<std::uint32_t>(pickups_.size());
    if (capacity == 0 || activeCount_ >= capacity) {
        return -1;
    }
    for (std::uint32_t attempt = 0; attempt < capacity; ++attempt) {
        const std::uint32_t index = (cursor_ + attempt) % capacity;
        Pickup& slot = pickups_[index];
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

bool PickupPool::retire(std::uint32_t index) noexcept {
    if (index >= pickups_.size() || !pickups_[index].alive) {
        return false;
    }
    pickups_[index].alive = false;
    if (activeCount_ > 0) {
        --activeCount_;
    }
    return true;
}

void PickupPool::update(float dt, const glm::vec2& playfieldHalfExtents) noexcept {
    if (dt <= 0.0f) {
        return;
    }
    for (std::uint32_t index = 0; index < pickups_.size(); ++index) {
        Pickup& pickup = pickups_[index];
        if (!pickup.alive) {
            continue;
        }
        pickup.age += dt;
        pickup.position.y -= pickup.fallSpeed * dt;
        pickup.position.x += std::cos(pickup.age * pickup.swayFrequency + pickup.phase) *
                             pickup.swayAmplitude * dt;
        if (pickup.age >= pickup.lifetime ||
            pickup.position.y < -playfieldHalfExtents.y - 1.0f) {
            retire(index);
        }
    }
}

}  // namespace cw::gameplay
