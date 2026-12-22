#include "gameplay/Hazard.h"

#include "gameplay/Campaign.h"

#include <algorithm>
#include <cmath>

namespace cw::gameplay {
namespace {

// 40 design pixels per world unit (1280 px height / 18 units = 40 px per unit).
constexpr float kPx = 1.0f / 40.0f;

HazardSizeStats pxStats(int health, float radiusPx, float diameterPx, int score) {
    HazardSizeStats s;
    s.health = health;
    s.radius = radiusPx * kPx;
    s.visualDiameter = diameterPx * kPx;
    s.score = score;
    return s;
}

}  // namespace

HazardBand hazardBand(int band) noexcept {
    switch (std::clamp(band, 1, 10)) {
        case 1:
        case 2:
            return {pxStats(54, 29.0f, 68.0f, 90), pxStats(14, 14.0f, 34.0f, 25),
                    pxStats(6, 9.0f, 22.0f, 10)};
        case 3:
        case 4:
            return {pxStats(76, 30.0f, 70.0f, 120), pxStats(20, 15.0f, 36.0f, 35),
                    pxStats(9, 9.0f, 22.0f, 15)};
        case 5:
        case 6:
            return {pxStats(102, 31.0f, 72.0f, 150), pxStats(27, 15.0f, 36.0f, 45),
                    pxStats(12, 10.0f, 24.0f, 20)};
        case 7:
        case 8:
            return {pxStats(138, 32.0f, 74.0f, 190), pxStats(36, 16.0f, 38.0f, 55),
                    pxStats(16, 10.0f, 24.0f, 25)};
        default:
            return {pxStats(182, 33.0f, 76.0f, 240), pxStats(48, 16.0f, 38.0f, 70),
                    pxStats(22, 11.0f, 26.0f, 30)};
    }
}

TemperatureModifiers hazardTemperatureModifiers(HazardTemperature temperature) noexcept {
    switch (temperature) {
        case HazardTemperature::Ember:
            return {1.15f, 1.10f, 1.20f};
        case HazardTemperature::Solar:
            return {1.30f, 1.18f, 1.40f};
        case HazardTemperature::Cold:
        default:
            return {1.0f, 1.0f, 1.0f};
    }
}

std::vector<HazardProfile> defaultHazardProfiles() {
    auto profile = [](const char* id, float density, float speedMinPx, float speedMaxPx,
                      float big, float small, float fragment, float cold, float ember, float solar,
                      HazardMovement movement, float angleMinDeg, float angleMaxDeg) {
        HazardProfile p;
        p.id = id;
        p.density = density;
        p.speedMin = speedMinPx * kPx;
        p.speedMax = speedMaxPx * kPx;
        p.mixBig = big;
        p.mixSmall = small;
        p.mixFragment = fragment;
        p.tempCold = cold;
        p.tempEmber = ember;
        p.tempSolar = solar;
        p.movement = movement;
        p.angleMinDeg = angleMinDeg;
        p.angleMaxDeg = angleMaxDeg;
        return p;
    };
    return {
        profile("cold_sparse", 0.85f, 95.0f, 145.0f, 0.20f, 0.65f, 0.15f, 1.0f, 0.0f, 0.0f,
                HazardMovement::Drift, -12.0f, 12.0f),
        profile("cold_crossing", 1.10f, 110.0f, 165.0f, 0.20f, 0.55f, 0.25f, 1.0f, 0.0f, 0.0f,
                HazardMovement::Crossing, -28.0f, 28.0f),
        profile("cold_dense", 1.38f, 115.0f, 175.0f, 0.30f, 0.55f, 0.15f, 1.0f, 0.0f, 0.0f,
                HazardMovement::Cluster, -18.0f, 18.0f),
        profile("ring_converging", 1.50f, 125.0f, 190.0f, 0.20f, 0.45f, 0.35f, 1.0f, 0.0f, 0.0f,
                HazardMovement::Converging, 20.0f, 32.0f),
        profile("shatterveil_mix", 1.55f, 110.0f, 200.0f, 0.30f, 0.45f, 0.25f, 0.60f, 0.40f, 0.0f,
                HazardMovement::Drift, -22.0f, 22.0f),
        profile("mixed_temperature", 1.56f, 125.0f, 185.0f, 0.35f, 0.45f, 0.20f, 0.55f, 0.45f, 0.0f,
                HazardMovement::Cluster, -22.0f, 22.0f),
        profile("ember_stream", 1.62f, 135.0f, 200.0f, 0.25f, 0.50f, 0.25f, 0.0f, 1.0f, 0.0f,
                HazardMovement::Crossing, -24.0f, 24.0f),
        profile("ember_alternating", 1.72f, 140.0f, 215.0f, 0.25f, 0.45f, 0.30f, 0.0f, 1.0f, 0.0f,
                HazardMovement::Alternating, 30.0f, 30.0f),
        profile("ember_dense", 1.88f, 145.0f, 220.0f, 0.35f, 0.45f, 0.20f, 0.0f, 1.0f, 0.0f,
                HazardMovement::Cluster, -18.0f, 18.0f),
        profile("solar_heated", 1.96f, 155.0f, 230.0f, 0.25f, 0.40f, 0.35f, 0.0f, 0.0f, 1.0f,
                HazardMovement::Crossing, -20.0f, 20.0f),
    };
}

const HazardProfile* findHazardProfile(const std::vector<HazardProfile>& profiles,
                                       std::string_view id) noexcept {
    for (const HazardProfile& p : profiles) {
        if (p.id == id) {
            return &p;
        }
    }
    return nullptr;
}

bool parseHazardMovement(std::string_view text, HazardMovement* out) noexcept {
    if (text == "drift") {
        if (out) *out = HazardMovement::Drift;
    } else if (text == "crossing") {
        if (out) *out = HazardMovement::Crossing;
    } else if (text == "cluster") {
        if (out) *out = HazardMovement::Cluster;
    } else if (text == "converging") {
        if (out) *out = HazardMovement::Converging;
    } else if (text == "alternating") {
        if (out) *out = HazardMovement::Alternating;
    } else if (text == "ricochet") {
        if (out) *out = HazardMovement::Ricochet;
    } else {
        return false;
    }
    return true;
}

bool parseHazardSize(std::string_view text, HazardSize* out) noexcept {
    if (text == "big") {
        if (out) *out = HazardSize::Big;
    } else if (text == "small") {
        if (out) *out = HazardSize::Small;
    } else if (text == "fragment") {
        if (out) *out = HazardSize::Fragment;
    } else {
        return false;
    }
    return true;
}

bool parseHazardTemperature(std::string_view text, HazardTemperature* out) noexcept {
    if (text == "cold") {
        if (out) *out = HazardTemperature::Cold;
    } else if (text == "ember") {
        if (out) *out = HazardTemperature::Ember;
    } else if (text == "solar") {
        if (out) *out = HazardTemperature::Solar;
    } else {
        return false;
    }
    return true;
}

const char* hazardMovementName(HazardMovement movement) noexcept {
    switch (movement) {
        case HazardMovement::Crossing: return "crossing";
        case HazardMovement::Cluster: return "cluster";
        case HazardMovement::Converging: return "converging";
        case HazardMovement::Alternating: return "alternating";
        case HazardMovement::Ricochet: return "ricochet";
        case HazardMovement::Drift:
        default: return "drift";
    }
}

const char* hazardSizeName(HazardSize size) noexcept {
    switch (size) {
        case HazardSize::Big: return "big";
        case HazardSize::Small: return "small";
        case HazardSize::Fragment:
        default: return "fragment";
    }
}

const char* hazardTemperatureName(HazardTemperature temperature) noexcept {
    switch (temperature) {
        case HazardTemperature::Ember: return "ember";
        case HazardTemperature::Solar: return "solar";
        case HazardTemperature::Cold:
        default: return "cold";
    }
}

const HazardProfile& HazardConfig::profileForWave(int wave) const noexcept {
    if (profiles.empty()) {
        static const HazardProfile kFallback = defaultHazardProfiles().front();
        return kFallback;
    }
    const int chapter = campaignChapterForWave(wave);
    const int index = ((chapter - 1) % static_cast<int>(profiles.size()));
    return profiles[static_cast<std::size_t>(index)];
}

void HazardPool::initialize(std::uint32_t capacity) {
    hazards_.assign(capacity, Hazard{});
    activeCount_ = 0;
    cursor_ = 0;
}

void HazardPool::clear() noexcept {
    for (Hazard& hazard : hazards_) {
        hazard.alive = false;
    }
    activeCount_ = 0;
    cursor_ = 0;
}

int HazardPool::spawn(const Hazard& prototype) noexcept {
    const std::size_t count = hazards_.size();
    if (count == 0) {
        return -1;
    }
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t index = (cursor_ + i) % count;
        if (!hazards_[index].alive) {
            hazards_[index] = prototype;
            hazards_[index].alive = true;
            ++activeCount_;
            cursor_ = static_cast<std::uint32_t>((index + 1) % count);
            return static_cast<int>(index);
        }
    }
    return -1;
}

bool HazardPool::retire(std::uint32_t index) noexcept {
    if (index >= hazards_.size() || !hazards_[index].alive) {
        return false;
    }
    hazards_[index].alive = false;
    if (activeCount_ > 0) {
        --activeCount_;
    }
    return true;
}

bool HazardPool::isAlive(std::uint32_t index) const noexcept {
    return index < hazards_.size() && hazards_[index].alive;
}

}  // namespace cw::gameplay
