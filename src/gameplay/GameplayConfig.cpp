#include "gameplay/GameplayConfig.h"

#include <algorithm>
#include <exception>
#include <fstream>
#include <sstream>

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
            (node.contains("lancer") && !readEnemyTuning(node.at("lancer"), &config.enemies.lancer, errorOut))) {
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

    // Sanity clamps so bad data cannot break the simulation.
    t.playerSpeed = std::max(0.0f, t.playerSpeed);
    t.playerRadius = std::max(0.05f, t.playerRadius);
    t.playerMaxHealth = std::max(1, t.playerMaxHealth);
    t.playerMaxShield = std::max(0, t.playerMaxShield);
    t.baseFireInterval = std::max(0.01f, t.baseFireInterval);
    t.projectilePoolCapacity = std::max(1, t.projectilePoolCapacity);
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
