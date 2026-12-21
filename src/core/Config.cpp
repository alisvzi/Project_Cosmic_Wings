#include "core/Config.h"

#include <exception>
#include <fstream>
#include <utility>

namespace cw::core {

bool Config::load(const std::filesystem::path& path, std::string* errorOut) {
    std::ifstream file(path);
    if (!file) {
        return false;
    }

    try {
        nlohmann::json root;
        file >> root;
        if (!root.is_object()) {
            if (errorOut != nullptr) {
                *errorOut = "config root must be a JSON object";
            }
            return false;
        }
        for (auto it = root.begin(); it != root.end(); ++it) {
            values_[it.key()] = it.value();
        }
        return true;
    } catch (const std::exception& ex) {
        if (errorOut != nullptr) {
            *errorOut = ex.what();
        }
        return false;
    }
}

bool Config::save(const std::filesystem::path& path) const {
    nlohmann::json root = nlohmann::json::object();
    for (const auto& [key, value] : values_) {
        root[key] = value;
    }

    std::ofstream file(path);
    if (!file) {
        return false;
    }
    file << root.dump(2) << '\n';
    return static_cast<bool>(file);
}

void Config::set(std::string key, nlohmann::json value) {
    values_[std::move(key)] = std::move(value);
}

bool Config::has(std::string_view key) const {
    return values_.find(std::string(key)) != values_.end();
}

std::string Config::getString(std::string_view key, std::string_view fallback) const {
    const auto it = values_.find(std::string(key));
    if (it == values_.end() || !it->second.is_string()) {
        return std::string(fallback);
    }
    return it->second.get<std::string>();
}

bool Config::getBool(std::string_view key, bool fallback) const {
    const auto it = values_.find(std::string(key));
    if (it == values_.end() || !it->second.is_boolean()) {
        return fallback;
    }
    return it->second.get<bool>();
}

int Config::getInt(std::string_view key, int fallback) const {
    const auto it = values_.find(std::string(key));
    if (it == values_.end() || !it->second.is_number_integer()) {
        return fallback;
    }
    return it->second.get<int>();
}

double Config::getDouble(std::string_view key, double fallback) const {
    const auto it = values_.find(std::string(key));
    if (it == values_.end() || !it->second.is_number()) {
        return fallback;
    }
    return it->second.get<double>();
}

Config Config::defaults() {
    Config config;
    config.set("window.title", "Project Cosmic Wings");
    config.set("window.width", 1920);
    config.set("window.height", 1080);
    config.set("window.resizable", true);
    config.set("window.highDpi", true);
    config.set("window.fullscreen", false);
    config.set("renderer.vsync", true);
    config.set("renderer.scale", 1.0);
    config.set("renderer.post.bloom", 0.55);
    config.set("renderer.post.threshold", 0.60);
    config.set("renderer.post.knee", 0.20);
    config.set("renderer.post.exposure", 1.0);
    config.set("renderer.post.vignette", 0.24);
    config.set("renderer.post.grain", 0.012);
    config.set("renderer.post.chromaticAberration", 0.35);
    config.set("renderer.post.scanlines", 0.0);
    config.set("renderer.post.saturation", 1.18);
    config.set("renderer.post.vibrance", 0.12);
    config.set("renderer.post.contrast", 0.18);
    config.set("renderer.post.sharpen", 0.35);
    config.set("renderer.post.fxaa", true);
    config.set("locale", "en");
    config.set("log.level", "info");
    return config;
}

}  // namespace cw::core
