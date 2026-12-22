#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <glm/glm.hpp>

namespace cw::gameplay {

/// Environmental asteroid hazards (Phase 6d-2, see
/// docs/HAZARDS_ENCOUNTERS_DESIGN.md §1). One entity family with independent
/// size and temperature properties.
enum class HazardSize {
    Big = 0,
    Small = 1,
    Fragment = 2,
};

enum class HazardTemperature {
    Cold = 0,
    Ember = 1,
    Solar = 2,
};

constexpr int kHazardSizeCount = 3;
constexpr int kHazardTemperatureCount = 3;

/// Spawn / movement pattern of one hazard profile.
enum class HazardMovement {
    Drift = 0,        // downward drift with a small lateral component
    Crossing = 1,     // diagonal stream (alternating sign per spawn)
    Cluster = 2,      // 2-4 related rocks spawned together
    Converging = 3,   // spawn from the upper sides towards the interior
    Alternating = 4,  // stream direction flips every 4 seconds
    Ricochet = 5,     // limited reflection from the lateral boundaries
};

/// Per-size tuning inside one chapter band (world units: 40 design px = 1 unit).
struct HazardSizeStats {
    int health = 10;
    float radius = 0.5f;
    float visualDiameter = 1.0f;
    int score = 10;
};

/// The three sizes of one chapter band (1..10).
struct HazardBand {
    HazardSizeStats big;
    HazardSizeStats small;
    HazardSizeStats fragment;
};

/// Band statistics from docs/HAZARDS_ENCOUNTERS_DESIGN.md §1.4 (clamped 1..10).
HazardBand hazardBand(int band) noexcept;

struct TemperatureModifiers {
    float health = 1.0f;
    float speed = 1.0f;
    float score = 1.0f;
};

TemperatureModifiers hazardTemperatureModifiers(HazardTemperature temperature) noexcept;

/// One authored hazard profile (catalogue §1.8). Speeds are world units/s.
struct HazardProfile {
    std::string id;
    float density = 0.85f;  // average root spawns per second
    float speedMin = 2.4f;
    float speedMax = 3.6f;
    float mixBig = 0.20f;
    float mixSmall = 0.65f;
    float mixFragment = 0.15f;
    float tempCold = 1.0f;
    float tempEmber = 0.0f;
    float tempSolar = 0.0f;
    HazardMovement movement = HazardMovement::Drift;
    float angleMinDeg = -12.0f;  // from vertically downward, positive leans right
    float angleMaxDeg = 12.0f;
};

/// The ten main catalogue profiles (chapter 1..10), mirrored in
/// assets/data/gameplay.json.
std::vector<HazardProfile> defaultHazardProfiles();

const HazardProfile* findHazardProfile(const std::vector<HazardProfile>& profiles,
                                       std::string_view id) noexcept;

bool parseHazardMovement(std::string_view text, HazardMovement* out) noexcept;
bool parseHazardSize(std::string_view text, HazardSize* out) noexcept;
bool parseHazardTemperature(std::string_view text, HazardTemperature* out) noexcept;
const char* hazardMovementName(HazardMovement movement) noexcept;
const char* hazardSizeName(HazardSize size) noexcept;
const char* hazardTemperatureName(HazardTemperature temperature) noexcept;

/// One live asteroid. Collision is a circle; rotation is presentation only.
struct Hazard {
    HazardSize size = HazardSize::Small;
    HazardTemperature temperature = HazardTemperature::Cold;
    glm::vec2 position{0.0f, 0.0f};
    glm::vec2 velocity{0.0f, 0.0f};
    float radius = 0.35f;
    float visualDiameter = 0.85f;
    float rotation = 0.0f;       // degrees
    float angularSpeed = 0.0f;   // degrees/s
    float age = 0.0f;
    float lifetime = 18.0f;
    float contactGrace = 0.0f;   // seconds of player-contact immunity (split children)
    float hitFlash = 0.0f;
    float driftPhase = 0.0f;
    float driftAmplitude = 0.0f;
    float alternateTimer = 0.0f;
    float alternateAngle = 0.0f;  // degrees, base direction for alternating streams
    int health = 1;
    int maxHealth = 1;
    int scoreValue = 10;
    int band = 1;
    int reflections = 0;
    bool ricochet = false;
    bool alternating = false;
    bool fromSplit = false;
    bool alive = false;
};

/// Fixed-capacity hazard pool (no allocations while spawning).
class HazardPool final {
public:
    HazardPool() = default;

    void initialize(std::uint32_t capacity);
    void clear() noexcept;

    /// Activates the first free slot with the prototype; returns its index or -1.
    int spawn(const Hazard& prototype) noexcept;
    bool retire(std::uint32_t index) noexcept;
    bool isAlive(std::uint32_t index) const noexcept;

    std::uint32_t activeCount() const noexcept { return activeCount_; }
    std::uint32_t capacity() const noexcept {
        return static_cast<std::uint32_t>(hazards_.size());
    }
    std::vector<Hazard>& hazards() noexcept { return hazards_; }
    const std::vector<Hazard>& hazards() const noexcept { return hazards_; }

private:
    std::vector<Hazard> hazards_;
    std::uint32_t activeCount_ = 0;
    std::uint32_t cursor_ = 0;
};

/// Hazard tuning parsed from the `hazards` section of gameplay.json.
struct HazardConfig {
    bool enabled = false;  // gameplay.json enables it; bare defaults stay enemy-only
    int poolCapacity = 96;
    float contactGrace = 0.30f;
    float retirementMargin = 1.2f;
    float maxLifetime = 18.0f;
    float coopHealthScale = 1.28f;
    float coopDensityScale = 1.06f;
    std::vector<HazardProfile> profiles = defaultHazardProfiles();

    /// Profile for a wave: the catalogue is indexed by chapter band (waves
    /// 1-10 use the first profile, 11-20 the second, ...) and wraps after the
    /// last profile.
    const HazardProfile& profileForWave(int wave) const noexcept;
};

}  // namespace cw::gameplay
