#include "gameplay/GameplayConfig.h"

#include <algorithm>
#include <array>
#include <exception>
#include <fstream>
#include <sstream>
#include <utility>

#include <nlohmann/json.hpp>

namespace cw::gameplay {
namespace {

void setError(std::string* errorOut, const std::string& message) {
    if (errorOut != nullptr) {
        *errorOut = message;
    }
}

bool readNumber(const nlohmann::json& node, const char* key, float* out,
                std::string* errorOut) {
    if (!node.contains(key)) {
        return true;
    }
    const nlohmann::json& value = node.at(key);
    if (!value.is_number()) {
        setError(errorOut, std::string("expected a number for '") + key + "'");
        return false;
    }
    *out = value.get<float>();
    return true;
}

bool readInt(const nlohmann::json& node, const char* key, int* out, std::string* errorOut) {
    if (!node.contains(key)) {
        return true;
    }
    const nlohmann::json& value = node.at(key);
    if (!value.is_number_integer()) {
        setError(errorOut, std::string("expected an integer for '") + key + "'");
        return false;
    }
    *out = value.get<int>();
    return true;
}

bool readBool(const nlohmann::json& node, const char* key, bool* out, std::string* errorOut) {
    if (!node.contains(key)) {
        return true;
    }
    const nlohmann::json& value = node.at(key);
    if (!value.is_boolean()) {
        setError(errorOut, std::string("expected a boolean for '") + key + "'");
        return false;
    }
    *out = value.get<bool>();
    return true;
}

bool readString(const nlohmann::json& node, const char* key, std::string* out,
                std::string* errorOut) {
    if (!node.contains(key)) {
        return true;
    }
    const nlohmann::json& value = node.at(key);
    if (!value.is_string() || value.get<std::string>().empty()) {
        setError(errorOut, std::string("expected a non-empty string for '") + key + "'");
        return false;
    }
    *out = value.get<std::string>();
    return true;
}

bool readVec2(const nlohmann::json& node, const char* key, glm::vec2* out,
              std::string* errorOut) {
    if (!node.contains(key)) {
        return true;
    }
    const nlohmann::json& value = node.at(key);
    if (!value.is_array() || value.size() != 2 || !value[0].is_number() ||
        !value[1].is_number()) {
        setError(errorOut, std::string("expected [x, y] for '") + key + "'");
        return false;
    }
    *out = {value[0].get<float>(), value[1].get<float>()};
    return true;
}

bool readColor(const nlohmann::json& node, const char* key, std::array<std::uint8_t, 3>* out,
               std::string* errorOut) {
    if (!node.contains(key)) {
        return true;
    }
    const nlohmann::json& value = node.at(key);
    if (!value.is_array() || value.size() != 3 || !value[0].is_number() ||
        !value[1].is_number() || !value[2].is_number()) {
        setError(errorOut, std::string("expected [r, g, b] for '") + key + "'");
        return false;
    }
    *out = {static_cast<std::uint8_t>(std::clamp(value[0].get<int>(), 0, 255)),
            static_cast<std::uint8_t>(std::clamp(value[1].get<int>(), 0, 255)),
            static_cast<std::uint8_t>(std::clamp(value[2].get<int>(), 0, 255))};
    return true;
}

bool readShotSpec(const nlohmann::json& node, ShotSpec* out, const std::string& prefix,
                  std::string* errorOut) {
    if (!node.is_object()) {
        setError(errorOut, prefix + " must be an object");
        return false;
    }
    ShotSpec shot = *out;
    if (!readNumber(node, "x", &shot.offsetX, errorOut) ||
        !readNumber(node, "y", &shot.offsetY, errorOut) ||
        !readNumber(node, "angle", &shot.angleDeg, errorOut) ||
        !readNumber(node, "speed", &shot.speedScale, errorOut) ||
        !readNumber(node, "damage", &shot.damageScale, errorOut) ||
        !readNumber(node, "radius", &shot.radiusScale, errorOut) ||
        !readInt(node, "pierce", &shot.pierce, errorOut) ||
        !readNumber(node, "splash", &shot.splashRadius, errorOut) ||
        !readNumber(node, "splashDamage", &shot.splashDamageScale, errorOut) ||
        !readInt(node, "chain", &shot.chainCount, errorOut) ||
        !readNumber(node, "chainRange", &shot.chainRange, errorOut) ||
        !readNumber(node, "chainDamage", &shot.chainDamageScale, errorOut)) {
        return false;
    }
    if (node.contains("visual")) {
        if (!node.at("visual").is_string() ||
            !parseShotVisual(node.at("visual").get<std::string>(), &shot.visual)) {
            setError(errorOut, prefix + ".visual must be one of bolt, heavy, lance, mortar, arc");
            return false;
        }
    }
    shot.speedScale = std::clamp(shot.speedScale, 0.05f, 5.0f);
    shot.damageScale = std::clamp(shot.damageScale, 0.05f, 50.0f);
    shot.radiusScale = std::clamp(shot.radiusScale, 0.1f, 10.0f);
    shot.pierce = std::clamp(shot.pierce, 1, 32);
    shot.splashRadius = std::max(0.0f, shot.splashRadius);
    shot.splashDamageScale = std::max(0.0f, shot.splashDamageScale);
    shot.chainCount = std::clamp(shot.chainCount, 0, 32);
    shot.chainRange = std::max(0.0f, shot.chainRange);
    shot.chainDamageScale = std::max(0.0f, shot.chainDamageScale);
    *out = shot;
    return true;
}

bool readWeaponLevel(const nlohmann::json& node, WeaponLevel* out, const std::string& prefix,
                     std::string* errorOut) {
    if (!node.is_object() || !node.contains("shots") || !node.at("shots").is_array()) {
        setError(errorOut, prefix + " must be an object with a 'shots' array");
        return false;
    }
    const nlohmann::json& list = node.at("shots");
    if (list.empty() || list.size() > 32) {
        setError(errorOut, prefix + ".shots must contain between 1 and 32 shots");
        return false;
    }
    WeaponLevel level;
    level.shots.reserve(list.size());
    for (std::size_t i = 0; i < list.size(); ++i) {
        ShotSpec shot;
        if (!readShotSpec(list[i], &shot, prefix + ".shots[" + std::to_string(i) + "]", errorOut)) {
            return false;
        }
        level.shots.push_back(shot);
    }
    *out = std::move(level);
    return true;
}

bool readWeaponDef(const nlohmann::json& node, WeaponDef* out, const std::string& prefix,
                   std::string* errorOut) {
    if (!node.is_object()) {
        setError(errorOut, prefix + " must be an object");
        return false;
    }
    WeaponDef def = *out;
    if (node.contains("nameKey")) {
        if (!node.at("nameKey").is_string()) {
            setError(errorOut, prefix + ".nameKey must be a string");
            return false;
        }
        def.nameKey = node.at("nameKey").get<std::string>();
    }
    if (!readColor(node, "accent", &def.accent, errorOut) ||
        !readColor(node, "box", &def.box, errorOut) ||
        !readColor(node, "ribbon", &def.ribbon, errorOut) ||
        !readNumber(node, "damage", &def.baseDamage, errorOut) ||
        !readNumber(node, "fireInterval", &def.fireInterval, errorOut) ||
        !readNumber(node, "projectileSpeed", &def.projectileSpeed, errorOut) ||
        !readNumber(node, "projectileRadius", &def.projectileRadius, errorOut) ||
        !readNumber(node, "projectileLifetime", &def.projectileLifetime, errorOut) ||
        !readNumber(node, "heatPerShot", &def.heatPerShot, errorOut) ||
        !readInt(node, "giftScore", &def.giftScore, errorOut) ||
        !readNumber(node, "splashDamage", &def.splashDamageScale, errorOut) ||
        !readNumber(node, "chainDamage", &def.chainDamageScale, errorOut)) {
        return false;
    }
    if (node.contains("levels")) {
        const nlohmann::json& list = node.at("levels");
        if (!list.is_array()) {
            setError(errorOut, prefix + ".levels must be an array");
            return false;
        }
        def.levels.clear();
        for (std::size_t i = 0; i < list.size(); ++i) {
            WeaponLevel level;
            if (!readWeaponLevel(list[i], &level,
                                 prefix + ".levels[" + std::to_string(i) + "]", errorOut)) {
                return false;
            }
            def.levels.push_back(std::move(level));
        }
    }
    def.baseDamage = std::max(0.1f, def.baseDamage);
    def.fireInterval = std::clamp(def.fireInterval, 0.02f, 10.0f);
    def.projectileSpeed = std::clamp(def.projectileSpeed, 0.5f, 200.0f);
    def.projectileRadius = std::clamp(def.projectileRadius, 0.02f, 5.0f);
    def.projectileLifetime = std::clamp(def.projectileLifetime, 0.1f, 20.0f);
    def.heatPerShot = std::clamp(def.heatPerShot, 0.0f, 1.0f);
    def.giftScore = std::max(0, def.giftScore);
    def.splashDamageScale = std::clamp(def.splashDamageScale, 0.0f, 2.0f);
    def.chainDamageScale = std::clamp(def.chainDamageScale, 0.0f, 2.0f);
    *out = std::move(def);
    return true;
}

/// Pads with the last level (or truncates) so every weapon has exactly
/// maxLevel + 1 levels and at least one shot per level.
void normaliseWeaponLevels(WeaponDef& def, int maxLevel) {
    if (def.levels.empty()) {
        def.levels.push_back(WeaponLevel{std::vector<ShotSpec>{ShotSpec{}}});
    }
    for (WeaponLevel& level : def.levels) {
        if (level.shots.empty()) {
            level.shots.push_back(ShotSpec{});
        }
    }
    const std::size_t wanted = static_cast<std::size_t>(maxLevel + 1);
    while (def.levels.size() < wanted) {
        def.levels.push_back(def.levels.back());
    }
    if (def.levels.size() > wanted) {
        def.levels.resize(wanted);
    }
}

bool readEnemyTuning(const nlohmann::json& node, EnemyTuning* out, std::string* errorOut) {
    if (!node.is_object()) {
        setError(errorOut, "enemy tuning entries must be objects");
        return false;
    }
    EnemyTuning tuning = *out;
    if (!readInt(node, "health", &tuning.health, errorOut) ||
        !readNumber(node, "speed", &tuning.speed, errorOut) ||
        !readNumber(node, "radius", &tuning.radius, errorOut) ||
        !readInt(node, "score", &tuning.score, errorOut) ||
        !readNumber(node, "fireInterval", &tuning.fireInterval, errorOut) ||
        !readNumber(node, "projectileSpeed", &tuning.projectileSpeed, errorOut) ||
        !readInt(node, "projectileDamage", &tuning.projectileDamage, errorOut) ||
        !readNumber(node, "swayAmplitude", &tuning.swayAmplitude, errorOut) ||
        !readNumber(node, "swayFrequency", &tuning.swayFrequency, errorOut)) {
        return false;
    }
    tuning.health = std::max(1, tuning.health);
    tuning.speed = std::max(0.0f, tuning.speed);
    tuning.radius = std::max(0.05f, tuning.radius);
    tuning.score = std::max(0, tuning.score);
    tuning.fireInterval = std::max(0.05f, tuning.fireInterval);
    tuning.projectileSpeed = std::max(0.1f, tuning.projectileSpeed);
    tuning.projectileDamage = std::max(1, tuning.projectileDamage);
    tuning.swayAmplitude = std::max(0.0f, tuning.swayAmplitude);
    tuning.swayFrequency = std::max(0.0f, tuning.swayFrequency);
    *out = tuning;
    return true;
}

bool readFormation(const nlohmann::json& node, FormationSpec* out, std::size_t index,
                   std::string* errorOut) {
    const std::string prefix = "wave.formations[" + std::to_string(index) + "]";
    if (!node.is_object()) {
        setError(errorOut, prefix + " must be an object");
        return false;
    }
    FormationSpec spec;
    if (!readNumber(node, "time", &spec.time, errorOut) ||
        !readNumber(node, "spacing", &spec.spacing, errorOut) ||
        !readNumber(node, "swayAmplitude", &spec.swayAmplitude, errorOut) ||
        !readNumber(node, "swayFrequency", &spec.swayFrequency, errorOut) ||
        !readInt(node, "count", &spec.count, errorOut) ||
        !readVec2(node, "origin", &spec.origin, errorOut)) {
        return false;
    }
    if (!node.contains("archetype") || !node.at("archetype").is_string()) {
        setError(errorOut, prefix + ".archetype must be a string");
        return false;
    }
    if (!parseArchetype(node.at("archetype").get<std::string>(), &spec.archetype)) {
        setError(errorOut, prefix + ".archetype is unknown: " +
                               node.at("archetype").get<std::string>());
        return false;
    }
    if (node.contains("shape")) {
        if (!node.at("shape").is_string() ||
            !parseFormationShape(node.at("shape").get<std::string>(), &spec.shape)) {
            setError(errorOut, prefix + ".shape must be one of line, v, arc");
            return false;
        }
    }
    spec.time = std::max(0.0f, spec.time);
    spec.count = std::clamp(spec.count, 1, 64);
    spec.spacing = std::max(0.05f, spec.spacing);
    spec.swayAmplitude = std::max(0.0f, spec.swayAmplitude);
    spec.swayFrequency = std::max(0.0f, spec.swayFrequency);
    *out = spec;
    return true;
}

bool readHazardProfile(const nlohmann::json& node, HazardProfile* out, std::size_t index,
                       std::string* errorOut) {
    const std::string prefix = "hazards.profiles[" + std::to_string(index) + "]";
    if (!node.is_object()) {
        setError(errorOut, prefix + " must be an object");
        return false;
    }
    if (!node.contains("id") || !node.at("id").is_string() ||
        node.at("id").get<std::string>().empty()) {
        setError(errorOut, prefix + ".id must be a non-empty string");
        return false;
    }
    HazardProfile profile;
    profile.id = node.at("id").get<std::string>();
    if (!readNumber(node, "density", &profile.density, errorOut) ||
        !readNumber(node, "speedMin", &profile.speedMin, errorOut) ||
        !readNumber(node, "speedMax", &profile.speedMax, errorOut) ||
        !readNumber(node, "angleMinDeg", &profile.angleMinDeg, errorOut) ||
        !readNumber(node, "angleMaxDeg", &profile.angleMaxDeg, errorOut)) {
        return false;
    }
    if (node.contains("mix")) {
        const nlohmann::json& mix = node.at("mix");
        if (!mix.is_array() || mix.size() != 3 || !mix[0].is_number() ||
            !mix[1].is_number() || !mix[2].is_number()) {
            setError(errorOut, prefix + ".mix must be [big, small, fragment]");
            return false;
        }
        float big = std::max(0.0f, mix[0].get<float>());
        float small = std::max(0.0f, mix[1].get<float>());
        float fragment = std::max(0.0f, mix[2].get<float>());
        float sum = big + small + fragment;
        if (sum <= 0.0f) {
            big = 1.0f;
            small = 0.0f;
            fragment = 0.0f;
            sum = 1.0f;
        }
        profile.mixBig = big / sum;
        profile.mixSmall = small / sum;
        profile.mixFragment = fragment / sum;
    }
    if (node.contains("temperature")) {
        const nlohmann::json& temperature = node.at("temperature");
        if (!temperature.is_object()) {
            setError(errorOut, prefix + ".temperature must be an object");
            return false;
        }
        if (!readNumber(temperature, "cold", &profile.tempCold, errorOut) ||
            !readNumber(temperature, "ember", &profile.tempEmber, errorOut) ||
            !readNumber(temperature, "solar", &profile.tempSolar, errorOut)) {
            return false;
        }
    }
    if (node.contains("movement")) {
        if (!node.at("movement").is_string() ||
            !parseHazardMovement(node.at("movement").get<std::string>(), &profile.movement)) {
            setError(errorOut, prefix +
                                   ".movement must be one of drift, crossing, cluster, converging, "
                                   "alternating, ricochet");
            return false;
        }
    }
    profile.density = std::max(0.0f, profile.density);
    profile.speedMin = std::max(0.05f, profile.speedMin);
    profile.speedMax = std::max(profile.speedMin, profile.speedMax);
    profile.tempCold = std::max(0.0f, profile.tempCold);
    profile.tempEmber = std::max(0.0f, profile.tempEmber);
    profile.tempSolar = std::max(0.0f, profile.tempSolar);
    const float tempSum = profile.tempCold + profile.tempEmber + profile.tempSolar;
    if (tempSum <= 0.0f) {
        profile.tempCold = 1.0f;
        profile.tempEmber = 0.0f;
        profile.tempSolar = 0.0f;
    } else {
        profile.tempCold /= tempSum;
        profile.tempEmber /= tempSum;
        profile.tempSolar /= tempSum;
    }
    if (profile.angleMinDeg > profile.angleMaxDeg) {
        std::swap(profile.angleMinDeg, profile.angleMaxDeg);
    }
    profile.angleMinDeg = std::clamp(profile.angleMinDeg, -80.0f, 80.0f);
    profile.angleMaxDeg = std::clamp(profile.angleMaxDeg, -80.0f, 80.0f);
    *out = std::move(profile);
    return true;
}

bool readHazards(const nlohmann::json& node, HazardConfig* out, std::string* errorOut) {
    if (!node.is_object()) {
        setError(errorOut, "'hazards' must be an object");
        return false;
    }
    HazardConfig hazards = *out;
    if (!readBool(node, "enabled", &hazards.enabled, errorOut) ||
        !readInt(node, "poolCapacity", &hazards.poolCapacity, errorOut) ||
        !readNumber(node, "contactGrace", &hazards.contactGrace, errorOut) ||
        !readNumber(node, "retirementMargin", &hazards.retirementMargin, errorOut) ||
        !readNumber(node, "maxLifetime", &hazards.maxLifetime, errorOut) ||
        !readNumber(node, "coopHealthScale", &hazards.coopHealthScale, errorOut) ||
        !readNumber(node, "coopDensityScale", &hazards.coopDensityScale, errorOut)) {
        return false;
    }
    if (node.contains("profiles")) {
        const nlohmann::json& list = node.at("profiles");
        if (!list.is_array() || list.empty()) {
            setError(errorOut, "'hazards.profiles' must be a non-empty array");
            return false;
        }
        hazards.profiles.clear();
        for (std::size_t i = 0; i < list.size(); ++i) {
            HazardProfile profile;
            if (!readHazardProfile(list[i], &profile, i, errorOut)) {
                return false;
            }
            hazards.profiles.push_back(std::move(profile));
        }
    }
    hazards.poolCapacity = std::clamp(hazards.poolCapacity, 1, 128);
    hazards.contactGrace = std::clamp(hazards.contactGrace, 0.0f, 5.0f);
    hazards.retirementMargin = std::clamp(hazards.retirementMargin, 0.0f, 10.0f);
    hazards.maxLifetime = std::clamp(hazards.maxLifetime, 1.0f, 60.0f);
    hazards.coopHealthScale = std::clamp(hazards.coopHealthScale, 0.1f, 10.0f);
    hazards.coopDensityScale = std::clamp(hazards.coopDensityScale, 0.0f, 10.0f);
    *out = std::move(hazards);
    return true;
}

bool readCourier(const nlohmann::json& node, CourierConfig* out, std::string* errorOut) {
    if (!node.is_object()) {
        setError(errorOut, "'courier' must be an object");
        return false;
    }
    CourierConfig courier = *out;
    if (!readBool(node, "enabled", &courier.enabled, errorOut) ||
        !readBool(node, "phase6bEnabled", &courier.phase6bEnabled, errorOut) ||
        !readNumber(node, "radius", &courier.radius, errorOut) ||
        !readNumber(node, "visualWidth", &courier.visualWidth, errorOut) ||
        !readNumber(node, "visualHeight", &courier.visualHeight, errorOut) ||
        !readNumber(node, "travelSpeed", &courier.travelSpeed, errorOut) ||
        !readNumber(node, "escapeDeadline", &courier.escapeDeadline, errorOut) ||
        !readNumber(node, "exitDuration", &courier.exitDuration, errorOut) ||
        !readNumber(node, "escapeWarning", &courier.escapeWarning, errorOut) ||
        !readNumber(node, "initialFireDelay", &courier.initialFireDelay, errorOut) ||
        !readNumber(node, "shotSpeed", &courier.shotSpeed, errorOut) ||
        !readNumber(node, "aimTelegraph", &courier.aimTelegraph, errorOut) ||
        !readNumber(node, "shotInterval", &courier.shotInterval, errorOut) ||
        !readInt(node, "shotDamage", &courier.shotDamage, errorOut) ||
        !readNumber(node, "coopHealthScale", &courier.coopHealthScale, errorOut) ||
        !readNumber(node, "rewardWindow", &courier.rewardWindow, errorOut) ||
        !readNumber(node, "rewardCoreDelay", &courier.rewardCoreDelay, errorOut)) {
        return false;
    }
    if (node.contains("chapters")) {
        const nlohmann::json& list = node.at("chapters");
        if (!list.is_array() || list.empty()) {
            setError(errorOut, "'courier.chapters' must be a non-empty array");
            return false;
        }
        courier.chapters.clear();
        for (std::size_t i = 0; i < list.size(); ++i) {
            const nlohmann::json& entry = list[i];
            if (!entry.is_object()) {
                setError(errorOut, "'courier.chapters' entries must be objects");
                return false;
            }
            CourierChapterStats stats;
            if (!readInt(entry, "chapter", &stats.chapter, errorOut) ||
                !readInt(entry, "hp", &stats.health, errorOut) ||
                !readInt(entry, "score", &stats.score, errorOut) ||
                !readNumber(entry, "pathSpeedMultiplier", &stats.pathSpeedMultiplier, errorOut) ||
                !readNumber(entry, "shotInterval", &stats.shotInterval, errorOut)) {
                return false;
            }
            if (stats.chapter < 1 || stats.chapter > kCampaignChapters) {
                setError(errorOut, "'courier.chapters[].chapter' must be within 1..10");
                return false;
            }
            for (const CourierChapterStats& existing : courier.chapters) {
                if (existing.chapter == stats.chapter) {
                    setError(errorOut, "duplicate 'courier.chapters[].chapter' entry");
                    return false;
                }
            }
            if (entry.contains("escorts")) {
                const nlohmann::json& escorts = entry.at("escorts");
                if (!escorts.is_array()) {
                    setError(errorOut, "'courier.chapters[].escorts' must be an array");
                    return false;
                }
                for (const nlohmann::json& item : escorts) {
                    EnemyArchetype archetype = EnemyArchetype::Drone;
                    if (!item.is_string() || !parseArchetype(item.get<std::string>(), &archetype)) {
                        setError(errorOut,
                                 "'courier.chapters[].escorts' must list drone, weaver or lancer");
                        return false;
                    }
                    stats.escorts.push_back(archetype);
                }
            }
            if (stats.health < 1 || stats.score < 0 || stats.pathSpeedMultiplier <= 0.0f ||
                stats.shotInterval <= 0.0f) {
                setError(errorOut, "'courier.chapters[]' has out-of-range values");
                return false;
            }
            courier.chapters.push_back(std::move(stats));
        }
    }
    courier.radius = std::clamp(courier.radius, 0.1f, 5.0f);
    courier.visualWidth = std::clamp(courier.visualWidth, 0.2f, 10.0f);
    courier.visualHeight = std::clamp(courier.visualHeight, 0.2f, 10.0f);
    courier.travelSpeed = std::clamp(courier.travelSpeed, 0.1f, 40.0f);
    courier.escapeDeadline = std::clamp(courier.escapeDeadline, 3.0f, 120.0f);
    courier.exitDuration = std::clamp(courier.exitDuration, 0.0f, 10.0f);
    courier.escapeWarning = std::clamp(courier.escapeWarning, 0.0f, courier.escapeDeadline);
    courier.initialFireDelay = std::clamp(courier.initialFireDelay, 0.0f, 60.0f);
    courier.shotSpeed = std::clamp(courier.shotSpeed, 0.5f, 40.0f);
    courier.aimTelegraph = std::clamp(courier.aimTelegraph, 0.0f, 3.0f);
    courier.shotInterval = std::clamp(courier.shotInterval, 0.1f, 30.0f);
    courier.shotDamage = std::max(0, courier.shotDamage);
    courier.coopHealthScale = std::clamp(courier.coopHealthScale, 0.1f, 10.0f);
    courier.rewardWindow = std::clamp(courier.rewardWindow, 0.0f, 30.0f);
    courier.rewardCoreDelay = std::clamp(courier.rewardCoreDelay, 0.0f, 10.0f);
    *out = std::move(courier);
    return true;
}

bool readSupplyRun(const nlohmann::json& node, SupplyRunConfig* out, std::string* errorOut) {
    if (!node.is_object()) {
        setError(errorOut, "'supplyRun' must be an object");
        return false;
    }
    SupplyRunConfig run = *out;
    if (!readBool(node, "enabled", &run.enabled, errorOut) ||
        !readNumber(node, "duration", &run.duration, errorOut) ||
        !readNumber(node, "hazardDensityMultiplier", &run.hazardDensityMultiplier, errorOut) ||
        !readInt(node, "maxHazards", &run.maxHazards, errorOut) ||
        !readBool(node, "allowBigAsteroids", &run.allowBigAsteroids, errorOut) ||
        !readBool(node, "allowRandomDrops", &run.allowRandomDrops, errorOut) ||
        !readBool(node, "allowEnemies", &run.allowEnemies, errorOut) ||
        !readNumber(node, "coopExtraCoreTime", &run.coopExtraCoreTime, errorOut)) {
        return false;
    }
    if (node.contains("deliveries")) {
        const nlohmann::json& list = node.at("deliveries");
        if (!list.is_array() || list.empty()) {
            setError(errorOut, "'supplyRun.deliveries' must be a non-empty array");
            return false;
        }
        run.deliveries.clear();
        for (std::size_t i = 0; i < list.size(); ++i) {
            const nlohmann::json& entry = list[i];
            if (!entry.is_object()) {
                setError(errorOut, "'supplyRun.deliveries' entries must be objects");
                return false;
            }
            SupplyDelivery delivery;
            if (!readNumber(entry, "time", &delivery.time, errorOut)) {
                return false;
            }
            if (!entry.contains("pickup") || !entry.at("pickup").is_string() ||
                !parsePickupTypeName(entry.at("pickup").get<std::string>(), &delivery.pickup)) {
                setError(errorOut, "'supplyRun.deliveries[].pickup' must be star_core or weapon_beacon");
                return false;
            }
            run.deliveries.push_back(delivery);
        }
        std::stable_sort(run.deliveries.begin(), run.deliveries.end(),
                         [](const SupplyDelivery& a, const SupplyDelivery& b) {
                             return a.time < b.time;
                         });
    }
    run.duration = std::clamp(run.duration, 1.0f, 120.0f);
    run.hazardDensityMultiplier = std::clamp(run.hazardDensityMultiplier, 0.0f, 5.0f);
    run.maxHazards = std::clamp(run.maxHazards, 0, 48);
    run.coopExtraCoreTime = std::clamp(run.coopExtraCoreTime, 0.0f, run.duration);
    for (SupplyDelivery& delivery : run.deliveries) {
        delivery.time = std::clamp(delivery.time, 0.0f, run.duration);
    }
    *out = std::move(run);
    return true;
}

bool readSentinel(const nlohmann::json& node, SentinelConfig* out, std::string* errorOut) {
    if (!node.is_object()) {
        setError(errorOut, "'sentinel' must be an object");
        return false;
    }
    SentinelConfig sentry = *out;
    if (!readBool(node, "enabled", &sentry.definitionEnabled, errorOut) ||
        !readString(node, "id", &sentry.id, errorOut) ||
        !readString(node, "nameKey", &sentry.nameKey, errorOut) ||
        !readString(node, "assetId", &sentry.assetId, errorOut) ||
        !readInt(node, "minChapter", &sentry.minChapter, errorOut) ||
        !readInt(node, "baseHp", &sentry.baseHp, errorOut) ||
        !readInt(node, "baseScore", &sentry.baseScore, errorOut) ||
        !readNumber(node, "radius", &sentry.radius, errorOut) ||
        !readNumber(node, "visualWidth", &sentry.visualWidth, errorOut) ||
        !readNumber(node, "visualHeight", &sentry.visualHeight, errorOut) ||
        !readNumber(node, "entrySpeed", &sentry.entrySpeed, errorOut) ||
        !readNumber(node, "patrolSpeed", &sentry.patrolSpeed, errorOut) ||
        !readNumber(node, "patrolHalfWidth", &sentry.patrolHalfWidth, errorOut) ||
        !readNumber(node, "coopHealthScale", &sentry.coopHealthScale, errorOut) ||
        !readNumber(node, "eliteChance", &sentry.eliteChance, errorOut) ||
        !readInt(node, "eliteLimitPerWave", &sentry.eliteLimitPerWave, errorOut) ||
        !readInt(node, "contactDamage", &sentry.contactDamage, errorOut) ||
        !readBool(node, "eliteEligible", &sentry.eliteEligible, errorOut) ||
        !readBool(node, "salvageEligible", &sentry.salvageEligible, errorOut) ||
        !readNumber(node, "randomDropChance", &sentry.randomDropChance, errorOut) ||
        !readString(node, "stationaryFallbackId", &sentry.stationaryFallbackId, errorOut) ||
        !readString(node, "patrolFallbackId", &sentry.patrolFallbackId, errorOut)) {
        return false;
    }
    if (node.contains("excludedChapters")) {
        const nlohmann::json& list = node.at("excludedChapters");
        if (!list.is_array() || list.empty()) {
            setError(errorOut, "'sentinel.excludedChapters' must be a non-empty array");
            return false;
        }
        sentry.excludedChapters.fill(0);
        std::size_t written = 0;
        for (const nlohmann::json& entry : list) {
            if (!entry.is_number_integer() || entry.get<int>() < 1 || entry.get<int>() > 10) {
                setError(errorOut, "'sentinel.excludedChapters' entries must be chapters 1..10");
                return false;
            }
            if (written >= sentry.excludedChapters.size()) {
                break;
            }
            sentry.excludedChapters[written++] = entry.get<int>();
        }
    }
    if (node.contains("armor")) {
        const nlohmann::json& armor = node.at("armor");
        SentinelArmorConfig parsed = sentry.armor;
        if (!armor.is_object() ||
            !readNumber(armor, "arcDegrees", &parsed.arcDegrees, errorOut) ||
            !readNumber(armor, "rotationSpeed", &parsed.rotationSpeed, errorOut) ||
            !readNumber(armor, "protectedDamageMultiplier", &parsed.protectedDamageMultiplier,
                        errorOut) ||
            !readNumber(armor, "prismDamageMultiplier", &parsed.prismDamageMultiplier, errorOut) ||
            !readNumber(armor, "mortarSplashMultiplier", &parsed.mortarSplashMultiplier, errorOut) ||
            !readNumber(armor, "arcChainMultiplier", &parsed.arcChainMultiplier, errorOut) ||
            !readNumber(armor, "ventDuration", &parsed.ventDuration, errorOut) ||
            !readInt(armor, "minimumDamage", &parsed.minimumDamage, errorOut) ||
            !readBool(armor, "reflectProjectiles", &parsed.reflectProjectiles, errorOut)) {
            setError(errorOut, "'sentinel.armor' is malformed");
            return false;
        }
        if (parsed.arcDegrees < 10.0f || parsed.arcDegrees > 180.0f) {
            setError(errorOut, "'sentinel.armor.arcDegrees' must be 10..180");
            return false;
        }
        sentry.armor = parsed;
    }
    if (node.contains("burst")) {
        const nlohmann::json& burst = node.at("burst");
        SentinelBurstConfig parsed = sentry.burst;
        if (!burst.is_object() || !readInt(burst, "shotCount", &parsed.shotCount, errorOut) ||
            !readNumber(burst, "shotSpacing", &parsed.shotSpacing, errorOut) ||
            !readNumber(burst, "cycleDuration", &parsed.cycleDuration, errorOut) ||
            !readNumber(burst, "telegraphDuration", &parsed.telegraphDuration, errorOut) ||
            !readNumber(burst, "projectileSpeed", &parsed.projectileSpeed, errorOut) ||
            !readBool(burst, "snapshotAim", &parsed.snapshotAim, errorOut) ||
            !readBool(burst, "alternateCoopTargets", &parsed.alternateCoopTargets, errorOut)) {
            setError(errorOut, "'sentinel.burst' is malformed");
            return false;
        }
        if (parsed.shotCount < 1) {
            setError(errorOut, "'sentinel.burst.shotCount' must be at least 1");
            return false;
        }
        sentry.burst = parsed;
    }
    sentry.minChapter = std::clamp(sentry.minChapter, 1, 10);
    sentry.baseHp = std::max(1, sentry.baseHp);
    sentry.baseScore = std::max(0, sentry.baseScore);
    sentry.radius = std::clamp(sentry.radius, 0.05f, 3.0f);
    sentry.visualWidth = std::clamp(sentry.visualWidth, 0.1f, 10.0f);
    sentry.visualHeight = std::clamp(sentry.visualHeight, 0.1f, 10.0f);
    sentry.entrySpeed = std::max(0.0f, sentry.entrySpeed);
    sentry.patrolSpeed = std::max(0.0f, sentry.patrolSpeed);
    sentry.patrolHalfWidth = std::max(0.0f, sentry.patrolHalfWidth);
    sentry.coopHealthScale = std::clamp(sentry.coopHealthScale, 1.0f, 4.0f);
    sentry.eliteChance = std::clamp(sentry.eliteChance, 0.0f, 1.0f);
    sentry.eliteLimitPerWave = std::clamp(sentry.eliteLimitPerWave, 0, 3);
    sentry.randomDropChance = std::clamp(sentry.randomDropChance, 0.0f, 1.0f);
    sentry.armor.arcDegrees = std::clamp(sentry.armor.arcDegrees, 10.0f, 180.0f);
    sentry.armor.rotationSpeed = std::max(0.0f, sentry.armor.rotationSpeed);
    sentry.armor.protectedDamageMultiplier =
        std::clamp(sentry.armor.protectedDamageMultiplier, 0.0f, 1.0f);
    sentry.armor.prismDamageMultiplier = std::clamp(sentry.armor.prismDamageMultiplier, 0.0f, 1.0f);
    sentry.armor.mortarSplashMultiplier =
        std::clamp(sentry.armor.mortarSplashMultiplier, 0.0f, 1.0f);
    sentry.armor.arcChainMultiplier = std::clamp(sentry.armor.arcChainMultiplier, 0.0f, 1.0f);
    sentry.armor.ventDuration = std::clamp(sentry.armor.ventDuration, 0.1f, 10.0f);
    sentry.armor.minimumDamage = std::max(0, sentry.armor.minimumDamage);
    sentry.burst.shotCount = std::clamp(sentry.burst.shotCount, 1, 8);
    sentry.burst.shotSpacing = std::clamp(sentry.burst.shotSpacing, 0.02f, 2.0f);
    sentry.burst.cycleDuration = std::clamp(sentry.burst.cycleDuration, 0.5f, 30.0f);
    sentry.burst.telegraphDuration = std::clamp(sentry.burst.telegraphDuration, 0.05f, 5.0f);
    sentry.burst.projectileSpeed = std::max(0.1f, sentry.burst.projectileSpeed);
    *out = std::move(sentry);
    return true;
}

bool parseConfig(const nlohmann::json& root, GameplayConfig* out, std::string* errorOut) {
    if (!root.is_object()) {
        setError(errorOut, "gameplay config root must be a JSON object");
        return false;
    }

    GameplayConfig config = GameplayConfig::defaults();
    GameplayTuning& t = config.tuning;
    SessionRules& r = config.rules;

    if (root.contains("tuning")) {
        const nlohmann::json& node = root.at("tuning");
        if (!node.is_object()) {
            setError(errorOut, "'tuning' must be an object");
            return false;
        }
        if (!readNumber(node, "playerSpeed", &t.playerSpeed, errorOut) ||
            !readNumber(node, "playerRadius", &t.playerRadius, errorOut) ||
            !readNumber(node, "playfieldMargin", &t.playfieldMargin, errorOut) ||
            !readInt(node, "playerMaxHealth", &t.playerMaxHealth, errorOut) ||
            !readInt(node, "playerMaxShield", &t.playerMaxShield, errorOut) ||
            !readVec2(node, "spawnP1", &t.spawnP1, errorOut) ||
            !readVec2(node, "spawnP2", &t.spawnP2, errorOut) ||
            !readVec2(node, "playfieldHalfExtents", &t.playfieldHalfExtents, errorOut) ||
            !readNumber(node, "baseFireInterval", &t.baseFireInterval, errorOut) ||
            !readNumber(node, "baseProjectileSpeed", &t.baseProjectileSpeed, errorOut) ||
            !readNumber(node, "baseProjectileDamage", &t.baseProjectileDamage, errorOut) ||
            !readNumber(node, "projectileRadius", &t.projectileRadius, errorOut) ||
            !readNumber(node, "projectileLifetime", &t.projectileLifetime, errorOut) ||
            !readInt(node, "projectilePoolCapacity", &t.projectilePoolCapacity, errorOut) ||
            !readNumber(node, "heatCoolPerSecond", &t.heatCoolPerSecond, errorOut) ||
            !readNumber(node, "overheatDuration", &t.overheatDuration, errorOut) ||
            !readNumber(node, "specialDuration", &t.specialDuration, errorOut) ||
            !readNumber(node, "specialCooldown", &t.specialCooldown, errorOut) ||
            !readNumber(node, "overdriveFireRateMultiplier", &t.overdriveFireRateMultiplier,
                        errorOut) ||
            !readNumber(node, "overdriveDamageMultiplier", &t.overdriveDamageMultiplier,
                        errorOut) ||
            !readInt(node, "enemyPoolCapacity", &t.enemyPoolCapacity, errorOut) ||
            !readInt(node, "enemyShotPoolCapacity", &t.enemyShotPoolCapacity, errorOut) ||
            !readInt(node, "enemyCollisionDamage", &t.enemyCollisionDamage, errorOut)) {
            return false;
        }
    }

    if (root.contains("rules")) {
        const nlohmann::json& node = root.at("rules");
        if (!node.is_object()) {
            setError(errorOut, "'rules' must be an object");
            return false;
        }
        if (!readInt(node, "sharedLives", &r.sharedLives, errorOut) ||
            !readNumber(node, "respawnDelay", &r.respawnDelay, errorOut) ||
            !readNumber(node, "respawnInvulnerability", &r.respawnInvulnerability, errorOut) ||
            !readNumber(node, "initialInvulnerability", &r.initialInvulnerability, errorOut) ||
            !readBool(node, "trackContributions", &r.trackContributions, errorOut)) {
            return false;
        }
    }

    if (root.contains("enemies")) {
        const nlohmann::json& node = root.at("enemies");
        if (!node.is_object()) {
            setError(errorOut, "'enemies' must be an object");
            return false;
        }
        if ((node.contains("drone") && !readEnemyTuning(node.at("drone"), &config.enemies.drone, errorOut)) ||
            (node.contains("weaver") && !readEnemyTuning(node.at("weaver"), &config.enemies.weaver, errorOut)) ||
            (node.contains("lancer") && !readEnemyTuning(node.at("lancer"), &config.enemies.lancer, errorOut)) ||
            (node.contains("sentinel") && !readEnemyTuning(node.at("sentinel"), &config.enemies.sentinel, errorOut))) {
            return false;
        }
    }

    if (root.contains("wave")) {
        const nlohmann::json& node = root.at("wave");
        if (!node.is_object()) {
            setError(errorOut, "'wave' must be an object");
            return false;
        }
        if (!readNumber(node, "clearDelay", &config.wave.clearDelay, errorOut) ||
            !readInt(node, "clearBonus", &config.wave.clearBonus, errorOut) ||
            !readNumber(node, "healthScalePerWave", &config.wave.healthScalePerWave, errorOut)) {
            return false;
        }
        if (node.contains("formations")) {
            const nlohmann::json& list = node.at("formations");
            if (!list.is_array()) {
                setError(errorOut, "'wave.formations' must be an array");
                return false;
            }
            config.wave.formations.clear();
            for (std::size_t i = 0; i < list.size(); ++i) {
                FormationSpec spec;
                if (!readFormation(list[i], &spec, i, errorOut)) {
                    return false;
                }
                config.wave.formations.push_back(spec);
            }
        }
        config.wave.clearDelay = std::max(0.0f, config.wave.clearDelay);
        config.wave.clearBonus = std::max(0, config.wave.clearBonus);
        config.wave.healthScalePerWave = std::max(0.0f, config.wave.healthScalePerWave);
    }

    if (root.contains("weapons")) {
        const nlohmann::json& node = root.at("weapons");
        if (!node.is_object()) {
            setError(errorOut, "'weapons' must be an object");
            return false;
        }
        WeaponCatalog catalog = defaultWeaponCatalog();
        if (!readInt(node, "maxLevel", &catalog.maxLevel, errorOut)) {
            return false;
        }
        catalog.maxLevel = std::clamp(catalog.maxLevel, 1, 20);
        if (node.contains("starter")) {
            if (!node.at("starter").is_string() ||
                !parseWeaponType(node.at("starter").get<std::string>(), &catalog.starter)) {
                setError(errorOut, "'weapons.starter' is not a known weapon id");
                return false;
            }
        }
        if (node.contains("defs")) {
            const nlohmann::json& defs = node.at("defs");
            if (!defs.is_object()) {
                setError(errorOut, "'weapons.defs' must be an object");
                return false;
            }
            for (auto it = defs.begin(); it != defs.end(); ++it) {
                WeaponType type = WeaponType::PulseRepeater;
                if (!parseWeaponType(it.key(), &type)) {
                    setError(errorOut, "unknown weapon id in 'weapons.defs': " + it.key());
                    return false;
                }
                WeaponDef def = defaultWeaponDef(type);
                if (!readWeaponDef(it.value(), &def, "weapons.defs." + it.key(), errorOut)) {
                    return false;
                }
                def.type = type;
                def.id = it.key();
                catalog.forType(type) = std::move(def);
            }
        }
        for (int index = 0; index < kWeaponCount; ++index) {
            normaliseWeaponLevels(catalog.defs[static_cast<std::size_t>(index)], catalog.maxLevel);
        }
        config.weapons = std::move(catalog);
    }

    if (root.contains("pickups")) {
        const nlohmann::json& node = root.at("pickups");
        if (!node.is_object()) {
            setError(errorOut, "'pickups' must be an object");
            return false;
        }
        PickupTuning& p = config.pickups;
        if (!readNumber(node, "dropChance", &p.dropChance, errorOut) ||
            !readInt(node, "maxDropsPerWave", &p.maxDropsPerWave, errorOut) ||
            !readNumber(node, "coreChance", &p.coreChance, errorOut) ||
            !readNumber(node, "fallSpeed", &p.fallSpeed, errorOut) ||
            !readNumber(node, "swayAmplitude", &p.swayAmplitude, errorOut) ||
            !readNumber(node, "swayFrequency", &p.swayFrequency, errorOut) ||
            !readNumber(node, "pickupRadius", &p.pickupRadius, errorOut) ||
            !readNumber(node, "lifetime", &p.lifetime, errorOut) ||
            !readInt(node, "coreScoreBase", &p.coreScoreBase, errorOut) ||
            !readInt(node, "coreScorePerLevel", &p.coreScorePerLevel, errorOut) ||
            !readInt(node, "maxPowerBonus", &p.maxPowerBonus, errorOut) ||
            !readInt(node, "giftScore", &p.giftScore, errorOut) ||
            !readInt(node, "pickupPoolCapacity", &p.pickupPoolCapacity, errorOut) ||
            !readNumber(node, "deathPenaltyHighThreshold", &p.deathPenaltyHighThreshold,
                        errorOut) ||
            !readInt(node, "deathPenaltyHighLoss", &p.deathPenaltyHighLoss, errorOut) ||
            !readInt(node, "charityBaseLevel", &p.charityBaseLevel, errorOut) ||
            !readInt(node, "charityPerWave", &p.charityPerWave, errorOut) ||
            !readInt(node, "charityBatch", &p.charityBatch, errorOut) ||
            !readNumber(node, "charityFallSpeed", &p.charityFallSpeed, errorOut) ||
            !readNumber(node, "charitySpawnSpread", &p.charitySpawnSpread, errorOut) ||
            !readNumber(node, "charityStartHeight", &p.charityStartHeight, errorOut) ||
            !readNumber(node, "charityRowSpacing", &p.charityRowSpacing, errorOut)) {
            return false;
        }
        if (node.contains("rngSeed")) {
            const nlohmann::json& seed = node.at("rngSeed");
            if (!seed.is_number_integer() && !seed.is_number_unsigned()) {
                setError(errorOut, "expected an integer for 'rngSeed'");
                return false;
            }
            p.rngSeed = seed.get<std::uint32_t>();
        }
    }

    if (root.contains("hazards")) {
        if (!readHazards(root.at("hazards"), &config.hazards, errorOut)) {
            return false;
        }
    }

    if (root.contains("courier")) {
        if (!readCourier(root.at("courier"), &config.courier, errorOut)) {
            return false;
        }
    }

    if (root.contains("supplyRun")) {
        if (!readSupplyRun(root.at("supplyRun"), &config.supplyRun, errorOut)) {
            return false;
        }
    }

    if (root.contains("features")) {
        const nlohmann::json& features = root.at("features");
        if (!features.is_object()) {
            setError(errorOut, "'features' must be an object");
            return false;
        }
        if (!readBool(features, "sentinel", &config.featuresSentinel, errorOut)) {
            return false;
        }
    }

    if (root.contains("sentinel")) {
        if (!readSentinel(root.at("sentinel"), &config.sentinel, errorOut)) {
            return false;
        }
    }

    // Sanity clamps so bad data cannot break the simulation.
    t.playerSpeed = std::max(0.0f, t.playerSpeed);
    t.playerRadius = std::max(0.05f, t.playerRadius);
    t.playerMaxHealth = std::max(1, t.playerMaxHealth);
    t.playerMaxShield = std::max(0, t.playerMaxShield);
    t.baseFireInterval = std::max(0.01f, t.baseFireInterval);
    t.projectilePoolCapacity = std::max(1, t.projectilePoolCapacity);
    t.heatCoolPerSecond = std::max(0.001f, t.heatCoolPerSecond);
    t.overheatDuration = std::max(0.0f, t.overheatDuration);
    t.enemyPoolCapacity = std::max(1, t.enemyPoolCapacity);
    t.enemyShotPoolCapacity = std::max(1, t.enemyShotPoolCapacity);
    t.enemyCollisionDamage = std::max(0, t.enemyCollisionDamage);
    t.specialDuration = std::max(0.0f, t.specialDuration);
    t.specialCooldown = std::max(0.0f, t.specialCooldown);
    t.overdriveFireRateMultiplier = std::max(0.1f, t.overdriveFireRateMultiplier);
    t.overdriveDamageMultiplier = std::max(0.1f, t.overdriveDamageMultiplier);
    r.sharedLives = std::max(0, r.sharedLives);
    r.respawnDelay = std::max(0.0f, r.respawnDelay);
    r.respawnInvulnerability = std::max(0.0f, r.respawnInvulnerability);
    r.initialInvulnerability = std::max(0.0f, r.initialInvulnerability);

    PickupTuning& p = config.pickups;
    p.dropChance = std::clamp(p.dropChance, 0.0f, 1.0f);
    p.maxDropsPerWave = std::clamp(p.maxDropsPerWave, 0, 16);
    p.coreChance = std::clamp(p.coreChance, 0.0f, 1.0f);
    p.fallSpeed = std::clamp(p.fallSpeed, 0.1f, 20.0f);
    p.swayAmplitude = std::clamp(p.swayAmplitude, 0.0f, 10.0f);
    p.swayFrequency = std::clamp(p.swayFrequency, 0.0f, 20.0f);
    p.pickupRadius = std::clamp(p.pickupRadius, 0.1f, 3.0f);
    p.lifetime = std::clamp(p.lifetime, 1.0f, 120.0f);
    p.coreScoreBase = std::max(0, p.coreScoreBase);
    p.coreScorePerLevel = std::max(0, p.coreScorePerLevel);
    p.maxPowerBonus = std::max(0, p.maxPowerBonus);
    p.giftScore = std::max(0, p.giftScore);
    p.pickupPoolCapacity = std::clamp(p.pickupPoolCapacity, 1, 256);
    p.deathPenaltyHighThreshold = std::clamp(p.deathPenaltyHighThreshold, 0.0f, 1.0f);
    p.deathPenaltyHighLoss = std::clamp(p.deathPenaltyHighLoss, 0, 30);
    p.charityBaseLevel = std::clamp(p.charityBaseLevel, 0, 20);
    p.charityPerWave = std::clamp(p.charityPerWave, 0, 5);
    p.charityBatch = std::clamp(p.charityBatch, 0, 32);
    p.charityFallSpeed = std::clamp(p.charityFallSpeed, 0.1f, 20.0f);
    p.charitySpawnSpread = std::clamp(p.charitySpawnSpread, 0.0f, 30.0f);
    p.charityStartHeight = std::clamp(p.charityStartHeight, 0.0f, 30.0f);
    p.charityRowSpacing = std::clamp(p.charityRowSpacing, 0.0f, 10.0f);
    if (p.rngSeed == 0) {
        p.rngSeed = 0x9E3779B9u;
    }

    if (out != nullptr) {
        *out = config;
    }
    return true;
}

}  // namespace

bool GameplayConfig::loadFromFile(const std::filesystem::path& path, GameplayConfig* out,
                                  std::string* errorOut) {
    std::ifstream file(path);
    if (!file) {
        setError(errorOut, "cannot open gameplay config: " + path.string());
        return false;
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return loadFromJson(buffer.str(), out, errorOut);
}

bool GameplayConfig::loadFromJson(const std::string& json, GameplayConfig* out,
                                  std::string* errorOut) {
    try {
        const nlohmann::json root = nlohmann::json::parse(json);
        return parseConfig(root, out, errorOut);
    } catch (const std::exception& ex) {
        setError(errorOut, ex.what());
        return false;
    }
}

}  // namespace cw::gameplay
