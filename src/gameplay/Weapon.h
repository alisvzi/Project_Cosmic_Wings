#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace cw::gameplay {

/// Five original weapon archetypes (Phase 6). Every weapon has power levels
/// 0..maxLevel; each level is an explicit volley table (see ShotSpec), so
/// upgrading changes the firing pattern and not just the damage number.
enum class WeaponType {
    PulseRepeater = 0,  // starter spread blaster
    NovaScatter = 1,    // short-range pellet fan
    PrismLance = 2,     // focused piercing lance
    CinderMortar = 3,   // explosive shells with splash damage
    ArcCoil = 4,        // short-range bolts that chain between enemies
};

constexpr int kWeaponCount = 5;

/// Presentation family of a shot; the simulation stores it so events and the
/// renderer can pick a matching effect. No gameplay effect.
enum class ShotVisual {
    Bolt = 0,
    Heavy = 1,
    Lance = 2,
    Mortar = 3,
    Arc = 4,
};

/// One projectile inside a volley. All scales multiply the owning weapon's
/// base stats; `pierce`, `splashRadius` and `chainCount` add projectile traits.
struct ShotSpec {
    float offsetX = 0.0f;            // muzzle offset (world units)
    float offsetY = 0.85f;           // muzzle offset (world units)
    float angleDeg = 0.0f;           // 0 = straight up, positive = to the right
    float speedScale = 1.0f;
    float damageScale = 1.0f;
    float radiusScale = 1.0f;
    int pierce = 1;                  // enemies a shot can hit before retiring
    float splashRadius = 0.0f;       // > 0: damages nearby enemies on impact
    float splashDamageScale = 0.0f;  // <= 0: use WeaponDef::splashDamageScale
    int chainCount = 0;              // > 0: arcs to nearby enemies on impact
    float chainRange = 0.0f;
    float chainDamageScale = 0.0f;   // <= 0: use WeaponDef::chainDamageScale
    ShotVisual visual = ShotVisual::Bolt;
};

struct WeaponLevel {
    std::vector<ShotSpec> shots;
};

struct WeaponDef {
    WeaponType type = WeaponType::PulseRepeater;
    std::string id;
    std::string nameKey;
    std::array<std::uint8_t, 3> accent{{150, 225, 255}};  // projectile / beacon glow
    std::array<std::uint8_t, 3> box{{28, 74, 102}};       // beacon crate body
    std::array<std::uint8_t, 3> ribbon{{214, 244, 255}};  // beacon ribbon
    float baseDamage = 10.0f;
    float fireInterval = 0.16f;
    float projectileSpeed = 26.0f;
    float projectileRadius = 0.22f;
    float projectileLifetime = 2.4f;
    float heatPerShot = 0.035f;
    int giftScore = 1000;
    float splashDamageScale = 0.6f;
    float chainDamageScale = 0.6f;
    std::vector<WeaponLevel> levels;  // index = power level

    int maxLevel() const noexcept {
        return levels.empty() ? 0 : static_cast<int>(levels.size()) - 1;
    }
    /// Volley for `powerLevel`, clamped to the available levels. Never null.
    const WeaponLevel& level(int powerLevel) const noexcept;
};

/// All weapon definitions plus the starter choice. `maxLevel` is the
/// authoritative cap; the parser normalises every weapon to maxLevel + 1
/// levels.
class WeaponCatalog final {
public:
    std::array<WeaponDef, kWeaponCount> defs{};
    WeaponType starter = WeaponType::PulseRepeater;
    int maxLevel = 10;

    const WeaponDef& forType(WeaponType type) const noexcept;
    WeaponDef& forType(WeaponType type) noexcept;
    const WeaponDef& starterDef() const noexcept { return forType(starter); }
};

/// Built-in catalog matching assets/data/gameplay.json (`weapons` section).
WeaponCatalog defaultWeaponCatalog();
WeaponDef defaultWeaponDef(WeaponType type);

const char* weaponId(WeaponType type) noexcept;
const char* weaponNameKey(WeaponType type) noexcept;
bool parseWeaponType(std::string_view text, WeaponType* out) noexcept;

const char* shotVisualName(ShotVisual visual) noexcept;
bool parseShotVisual(std::string_view text, ShotVisual* out) noexcept;

}  // namespace cw::gameplay
