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
                        errorOut)) {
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

    // Sanity clamps so bad data cannot break the simulation.
    t.playerSpeed = std::max(0.0f, t.playerSpeed);
    t.playerRadius = std::max(0.05f, t.playerRadius);
    t.playerMaxHealth = std::max(1, t.playerMaxHealth);
    t.playerMaxShield = std::max(0, t.playerMaxShield);
    t.baseFireInterval = std::max(0.01f, t.baseFireInterval);
    t.projectilePoolCapacity = std::max(1, t.projectilePoolCapacity);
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
