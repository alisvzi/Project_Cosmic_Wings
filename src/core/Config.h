#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

#include <nlohmann/json.hpp>

namespace cw::core {

/// Flat key/value application configuration backed by a JSON object.
/// Phase 1 uses string/boolean/number accessors with defaults; it is the
/// single place settings (locale, window, graphics) are read from.
class Config final {
public:
    Config() = default;

    /// Loads optional config file. Missing file leaves defaults intact and
    /// returns false; malformed file is reported through errorOut.
    bool load(const std::filesystem::path& path, std::string* errorOut = nullptr);

    bool save(const std::filesystem::path& path) const;

    void set(std::string key, nlohmann::json value);
    bool has(std::string_view key) const;

    std::string getString(std::string_view key, std::string_view fallback) const;
    bool getBool(std::string_view key, bool fallback) const;
    int getInt(std::string_view key, int fallback) const;
    double getDouble(std::string_view key, double fallback) const;

    /// Creates the default configuration used when no config file is present.
    static Config defaults();

private:
    std::unordered_map<std::string, nlohmann::json> values_;
};

}  // namespace cw::core
