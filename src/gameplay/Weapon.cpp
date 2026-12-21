#include "gameplay/Weapon.h"

#include <algorithm>
#include <initializer_list>
#include <utility>

namespace cw::gameplay {
namespace {

ShotSpec makeShot(float x, float angleDeg, float damageScale = 1.0f, float radiusScale = 1.0f,
                  ShotVisual visual = ShotVisual::Bolt) {
    ShotSpec shot;
    shot.offsetX = x;
    shot.angleDeg = angleDeg;
    shot.damageScale = damageScale;
    shot.radiusScale = radiusScale;
    shot.visual = visual;
    return shot;
}

WeaponLevel makeLevel(std::vector<ShotSpec> shots) {
    WeaponLevel level;
    level.shots = std::move(shots);
    return level;
}

/// Symmetric pellet fan around straight-up. `centerDamage` only affects the
/// 0-degree pellet.
std::vector<ShotSpec> fan(std::initializer_list<float> angles, float centerDamage = 1.0f) {
    std::vector<ShotSpec> shots;
    shots.reserve(angles.size());
    for (const float angle : angles) {
        shots.push_back(makeShot(0.0f, angle, angle == 0.0f ? centerDamage : 1.0f));
    }
    return shots;
}

ShotSpec lance(float x, float damageScale, float radiusScale, int pierce,
               ShotVisual visual = ShotVisual::Lance) {
    ShotSpec shot = makeShot(x, 0.0f, damageScale, radiusScale, visual);
    shot.pierce = pierce;
    return shot;
}

ShotSpec mortar(float x, float damageScale, float radiusScale, float splash) {
    ShotSpec shot = makeShot(x, 0.0f, damageScale, radiusScale, ShotVisual::Mortar);
    shot.splashRadius = splash;
    return shot;
}

ShotSpec arc(float x, float damageScale, int chain, float range, float chainDamage = 0.0f) {
    ShotSpec shot = makeShot(x, 0.0f, damageScale, 1.0f, ShotVisual::Arc);
    shot.chainCount = chain;
    shot.chainRange = range;
    shot.chainDamageScale = chainDamage;
    return shot;
}

WeaponDef makePulseRepeater() {
    WeaponDef def;
    def.type = WeaponType::PulseRepeater;
    def.id = "pulse_repeater";
    def.nameKey = "WEAPON_PULSE_REPEATER";
    def.accent = {{150, 225, 255}};
    def.box = {{28, 74, 102}};
    def.ribbon = {{214, 244, 255}};
    def.baseDamage = 10.0f;
    def.fireInterval = 0.16f;
    def.projectileSpeed = 26.0f;
    def.projectileRadius = 0.2f;
    def.projectileLifetime = 2.4f;
    def.heatPerShot = 0.035f;
    def.giftScore = 1000;

    def.levels = {
        makeLevel({makeShot(0.0f, 0.0f)}),
        makeLevel({makeShot(-0.22f, 0.0f), makeShot(0.22f, 0.0f)}),
        makeLevel({makeShot(-0.32f, 0.0f), makeShot(0.0f, 0.0f), makeShot(0.32f, 0.0f)}),
        makeLevel({makeShot(-0.34f, -5.5f), makeShot(0.0f, 0.0f), makeShot(0.34f, 5.5f)}),
        makeLevel({makeShot(-0.34f, -11.5f), makeShot(0.0f, 0.0f), makeShot(0.34f, 11.5f)}),
        makeLevel({makeShot(-0.15f, 0.0f), makeShot(0.15f, 0.0f), makeShot(-0.45f, -13.0f),
                   makeShot(0.45f, 13.0f)}),
        makeLevel({makeShot(-0.3f, -6.0f), makeShot(0.0f, 0.0f), makeShot(0.3f, 6.0f),
                   makeShot(-0.62f, -14.0f), makeShot(0.62f, 14.0f)}),
        makeLevel({makeShot(-0.34f, -6.0f), makeShot(0.0f, 0.0f), makeShot(0.34f, 6.0f),
                   makeShot(-0.7f, -16.0f), makeShot(0.7f, 16.0f)}),
        makeLevel({makeShot(-0.16f, 0.0f), makeShot(0.16f, 0.0f), makeShot(-0.38f, -8.0f),
                   makeShot(0.38f, 8.0f), makeShot(-0.72f, -18.0f), makeShot(0.72f, 18.0f)}),
        makeLevel({makeShot(-0.16f, 0.0f), makeShot(0.16f, 0.0f), makeShot(-0.36f, -6.0f),
                   makeShot(0.36f, 6.0f), makeShot(-0.62f, -13.0f), makeShot(0.62f, 13.0f),
                   makeShot(-0.86f, -20.0f), makeShot(0.86f, 20.0f)}),
        makeLevel({makeShot(0.0f, 0.0f, 3.2f, 1.9f, ShotVisual::Heavy), makeShot(-0.16f, 0.0f),
                   makeShot(0.16f, 0.0f), makeShot(-0.36f, -6.0f), makeShot(0.36f, 6.0f),
                   makeShot(-0.62f, -13.0f), makeShot(0.62f, 13.0f), makeShot(-0.86f, -20.0f),
                   makeShot(0.86f, 20.0f)}),
    };
    return def;
}

WeaponDef makeNovaScatter() {
    WeaponDef def;
    def.type = WeaponType::NovaScatter;
    def.id = "nova_scatter";
    def.nameKey = "WEAPON_NOVA_SCATTER";
    def.accent = {{255, 210, 74}};
    def.box = {{106, 74, 18}};
    def.ribbon = {{255, 233, 168}};
    def.baseDamage = 8.0f;
    def.fireInterval = 0.34f;
    def.projectileSpeed = 24.0f;
    def.projectileRadius = 0.2f;
    def.projectileLifetime = 1.1f;
    def.heatPerShot = 0.07f;
    def.giftScore = 1000;

    std::vector<ShotSpec> level8 = fan({-32.0f, -24.0f, -16.0f, -8.0f, 0.0f, 8.0f, 16.0f, 24.0f, 32.0f}, 1.6f);
    for (ShotSpec& shot : level8) {
        if (shot.angleDeg == 0.0f) {
            shot.radiusScale = 1.3f;
        }
    }
    std::vector<ShotSpec> level10 = fan({-35.0f, -28.0f, -21.0f, -14.0f, -7.0f, 0.0f, 7.0f, 14.0f,
                                         21.0f, 28.0f, 35.0f});
    level10.insert(level10.begin(), makeShot(0.0f, 0.0f, 2.2f, 1.5f, ShotVisual::Heavy));

    def.levels = {
        makeLevel(fan({-8.0f, 0.0f, 8.0f})),
        makeLevel(fan({-12.0f, -4.0f, 4.0f, 12.0f})),
        makeLevel(fan({-16.0f, -8.0f, 0.0f, 8.0f, 16.0f})),
        makeLevel(fan({-20.0f, -10.0f, 0.0f, 10.0f, 20.0f})),
        makeLevel(fan({-25.0f, -15.0f, -5.0f, 5.0f, 15.0f, 25.0f})),
        makeLevel(fan({-30.0f, -20.0f, -10.0f, 0.0f, 10.0f, 20.0f, 30.0f})),
        makeLevel(fan({-30.0f, -20.0f, -10.0f, 0.0f, 10.0f, 20.0f, 30.0f}, 1.4f)),
        makeLevel(fan({-32.0f, -24.0f, -16.0f, -8.0f, 0.0f, 8.0f, 16.0f, 24.0f, 32.0f})),
        makeLevel(std::move(level8)),
        makeLevel(fan({-35.0f, -28.0f, -21.0f, -14.0f, -7.0f, 0.0f, 7.0f, 14.0f, 21.0f, 28.0f,
                       35.0f})),
        makeLevel(std::move(level10)),
    };
    return def;
}

WeaponDef makePrismLance() {
    WeaponDef def;
    def.type = WeaponType::PrismLance;
    def.id = "prism_lance";
    def.nameKey = "WEAPON_PRISM_LANCE";
    def.accent = {{255, 107, 214}};
    def.box = {{92, 30, 76}};
    def.ribbon = {{255, 179, 236}};
    def.baseDamage = 26.0f;
    def.fireInterval = 0.42f;
    def.projectileSpeed = 34.0f;
    def.projectileRadius = 0.2f;
    def.projectileLifetime = 2.0f;
    def.heatPerShot = 0.12f;
    def.giftScore = 1200;

    def.levels = {
        makeLevel({lance(0.0f, 1.0f, 1.0f, 1)}),
        makeLevel({lance(0.0f, 1.2f, 1.0f, 1)}),
        makeLevel({lance(0.0f, 1.4f, 1.0f, 2)}),
        makeLevel({lance(0.0f, 1.6f, 1.2f, 2)}),
        makeLevel({lance(-0.28f, 1.3f, 1.0f, 2), lance(0.28f, 1.3f, 1.0f, 2)}),
        makeLevel({lance(-0.3f, 1.5f, 1.0f, 2), lance(0.3f, 1.5f, 1.0f, 2)}),
        makeLevel({lance(-0.3f, 1.7f, 1.0f, 3), lance(0.3f, 1.7f, 1.0f, 3)}),
        makeLevel({lance(-0.4f, 1.5f, 1.0f, 3), lance(0.0f, 1.5f, 1.0f, 3),
                   lance(0.4f, 1.5f, 1.0f, 3)}),
        makeLevel({lance(-0.42f, 1.8f, 1.0f, 3), lance(0.0f, 1.8f, 1.0f, 3),
                   lance(0.42f, 1.8f, 1.0f, 3)}),
        makeLevel({lance(-0.42f, 2.0f, 1.3f, 4), lance(0.0f, 2.0f, 1.3f, 4),
                   lance(0.42f, 2.0f, 1.3f, 4)}),
        makeLevel({lance(-0.5f, 1.6f, 1.0f, 3), lance(0.0f, 4.0f, 2.0f, 8, ShotVisual::Heavy),
                   lance(0.5f, 1.6f, 1.0f, 3)}),
    };
    return def;
}

WeaponDef makeCinderMortar() {
    WeaponDef def;
    def.type = WeaponType::CinderMortar;
    def.id = "cinder_mortar";
    def.nameKey = "WEAPON_CINDER_MORTAR";
    def.accent = {{255, 106, 74}};
    def.box = {{94, 30, 20}};
    def.ribbon = {{255, 179, 158}};
    def.baseDamage = 18.0f;
    def.fireInterval = 0.55f;
    def.projectileSpeed = 20.0f;
    def.projectileRadius = 0.3f;
    def.projectileLifetime = 2.2f;
    def.heatPerShot = 0.16f;
    def.giftScore = 1200;
    def.splashDamageScale = 0.6f;

    def.levels = {
        makeLevel({mortar(0.0f, 1.0f, 1.0f, 1.6f)}),
        makeLevel({mortar(0.0f, 1.15f, 1.0f, 1.9f)}),
        makeLevel({mortar(0.0f, 1.3f, 1.05f, 2.2f)}),
        makeLevel({mortar(-0.45f, 1.0f, 1.0f, 1.8f), mortar(0.45f, 1.0f, 1.0f, 1.8f)}),
        makeLevel({mortar(-0.5f, 1.15f, 1.0f, 2.1f), mortar(0.5f, 1.15f, 1.0f, 2.1f)}),
        makeLevel({mortar(-0.5f, 1.3f, 1.0f, 2.4f), mortar(0.5f, 1.3f, 1.0f, 2.4f)}),
        makeLevel({mortar(-0.6f, 1.0f, 1.0f, 1.9f), mortar(0.0f, 1.0f, 1.0f, 1.9f),
                   mortar(0.6f, 1.0f, 1.0f, 1.9f)}),
        makeLevel({mortar(-0.62f, 1.15f, 1.0f, 2.2f), mortar(0.0f, 1.15f, 1.0f, 2.2f),
                   mortar(0.62f, 1.15f, 1.0f, 2.2f)}),
        makeLevel({mortar(-0.62f, 1.3f, 1.05f, 2.5f), mortar(0.0f, 1.3f, 1.05f, 2.5f),
                   mortar(0.62f, 1.3f, 1.05f, 2.5f)}),
        makeLevel({mortar(-0.62f, 1.3f, 1.0f, 2.5f), mortar(0.0f, 2.2f, 1.6f, 2.8f),
                   mortar(0.62f, 1.3f, 1.0f, 2.5f)}),
        makeLevel({mortar(-0.7f, 1.4f, 1.05f, 2.4f), mortar(0.0f, 2.8f, 1.8f, 3.4f),
                   mortar(0.7f, 1.4f, 1.05f, 2.4f)}),
    };
    return def;
}

WeaponDef makeArcCoil() {
    WeaponDef def;
    def.type = WeaponType::ArcCoil;
    def.id = "arc_coil";
    def.nameKey = "WEAPON_ARC_COIL";
    def.accent = {{92, 242, 200}};
    def.box = {{18, 82, 72}};
    def.ribbon = {{184, 255, 238}};
    def.baseDamage = 12.0f;
    def.fireInterval = 0.22f;
    def.projectileSpeed = 22.0f;
    def.projectileRadius = 0.22f;
    def.projectileLifetime = 1.3f;
    def.heatPerShot = 0.06f;
    def.giftScore = 1200;
    def.chainDamageScale = 0.6f;

    def.levels = {
        makeLevel({arc(0.0f, 1.0f, 1, 3.0f)}),
        makeLevel({arc(0.0f, 1.0f, 2, 3.2f)}),
        makeLevel({arc(0.0f, 1.15f, 2, 3.6f)}),
        makeLevel({arc(-0.35f, 1.0f, 2, 3.4f), arc(0.35f, 1.0f, 2, 3.4f)}),
        makeLevel({arc(-0.35f, 1.0f, 3, 3.8f), arc(0.35f, 1.0f, 3, 3.8f)}),
        makeLevel({arc(-0.35f, 1.2f, 3, 4.2f), arc(0.35f, 1.2f, 3, 4.2f)}),
        makeLevel({arc(-0.55f, 1.0f, 3, 4.2f), arc(0.0f, 1.0f, 3, 4.2f),
                   arc(0.55f, 1.0f, 3, 4.2f)}),
        makeLevel({arc(-0.55f, 1.15f, 4, 4.5f), arc(0.0f, 1.15f, 4, 4.5f),
                   arc(0.55f, 1.15f, 4, 4.5f)}),
        makeLevel({arc(-0.55f, 1.25f, 5, 4.8f), arc(0.0f, 1.25f, 5, 4.8f),
                   arc(0.55f, 1.25f, 5, 4.8f)}),
        makeLevel({arc(-0.7f, 1.25f, 5, 5.0f), arc(-0.23f, 1.25f, 5, 5.0f),
                   arc(0.23f, 1.25f, 5, 5.0f), arc(0.7f, 1.25f, 5, 5.0f)}),
        makeLevel({arc(-0.7f, 1.6f, 7, 6.0f, 0.75f), arc(-0.23f, 1.6f, 7, 6.0f, 0.75f),
                   arc(0.23f, 1.6f, 7, 6.0f, 0.75f), arc(0.7f, 1.6f, 7, 6.0f, 0.75f)}),
    };
    return def;
}

}  // namespace

const WeaponLevel& WeaponDef::level(int powerLevel) const noexcept {
    static const WeaponLevel kFallback{std::vector<ShotSpec>{ShotSpec{}}};
    if (levels.empty()) {
        return kFallback;
    }
    const int clamped = std::clamp(powerLevel, 0, static_cast<int>(levels.size()) - 1);
    return levels[static_cast<std::size_t>(clamped)];
}

const WeaponDef& WeaponCatalog::forType(WeaponType type) const noexcept {
    const int index = std::clamp(static_cast<int>(type), 0, kWeaponCount - 1);
    return defs[static_cast<std::size_t>(index)];
}

WeaponDef& WeaponCatalog::forType(WeaponType type) noexcept {
    const int index = std::clamp(static_cast<int>(type), 0, kWeaponCount - 1);
    return defs[static_cast<std::size_t>(index)];
}

WeaponDef defaultWeaponDef(WeaponType type) {
    switch (type) {
        case WeaponType::PulseRepeater:
            return makePulseRepeater();
        case WeaponType::NovaScatter:
            return makeNovaScatter();
        case WeaponType::PrismLance:
            return makePrismLance();
        case WeaponType::CinderMortar:
            return makeCinderMortar();
        case WeaponType::ArcCoil:
            return makeArcCoil();
    }
    return makePulseRepeater();
}

WeaponCatalog defaultWeaponCatalog() {
    WeaponCatalog catalog;
    catalog.starter = WeaponType::PulseRepeater;
    catalog.maxLevel = 10;
    for (int index = 0; index < kWeaponCount; ++index) {
        catalog.defs[static_cast<std::size_t>(index)] =
            defaultWeaponDef(static_cast<WeaponType>(index));
    }
    return catalog;
}

const char* weaponId(WeaponType type) noexcept {
    switch (type) {
        case WeaponType::PulseRepeater:
            return "pulse_repeater";
        case WeaponType::NovaScatter:
            return "nova_scatter";
        case WeaponType::PrismLance:
            return "prism_lance";
        case WeaponType::CinderMortar:
            return "cinder_mortar";
        case WeaponType::ArcCoil:
            return "arc_coil";
    }
    return "pulse_repeater";
}

const char* weaponNameKey(WeaponType type) noexcept {
    switch (type) {
        case WeaponType::PulseRepeater:
            return "WEAPON_PULSE_REPEATER";
        case WeaponType::NovaScatter:
            return "WEAPON_NOVA_SCATTER";
        case WeaponType::PrismLance:
            return "WEAPON_PRISM_LANCE";
        case WeaponType::CinderMortar:
            return "WEAPON_CINDER_MORTAR";
        case WeaponType::ArcCoil:
            return "WEAPON_ARC_COIL";
    }
    return "WEAPON_PULSE_REPEATER";
}

bool parseWeaponType(std::string_view text, WeaponType* out) noexcept {
    for (int index = 0; index < kWeaponCount; ++index) {
        const auto type = static_cast<WeaponType>(index);
        if (text == weaponId(type)) {
            if (out != nullptr) {
                *out = type;
            }
            return true;
        }
    }
    return false;
}

const char* shotVisualName(ShotVisual visual) noexcept {
    switch (visual) {
        case ShotVisual::Bolt:
            return "bolt";
        case ShotVisual::Heavy:
            return "heavy";
        case ShotVisual::Lance:
            return "lance";
        case ShotVisual::Mortar:
            return "mortar";
        case ShotVisual::Arc:
            return "arc";
    }
    return "bolt";
}

bool parseShotVisual(std::string_view text, ShotVisual* out) noexcept {
    if (text == "bolt") {
        if (out != nullptr) *out = ShotVisual::Bolt;
        return true;
    }
    if (text == "heavy") {
        if (out != nullptr) *out = ShotVisual::Heavy;
        return true;
    }
    if (text == "lance") {
        if (out != nullptr) *out = ShotVisual::Lance;
        return true;
    }
    if (text == "mortar") {
        if (out != nullptr) *out = ShotVisual::Mortar;
        return true;
    }
    if (text == "arc") {
        if (out != nullptr) *out = ShotVisual::Arc;
        return true;
    }
    return false;
}

}  // namespace cw::gameplay
