#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace cw::localization {

/// True for stable catalog keys: `[A-Z][A-Z0-9_]*` (e.g. HUD_WAVE).
bool isValidKey(std::string_view key) noexcept;

/// Extracts `{name}` placeholder identifiers from a catalog value, in order of
/// appearance (duplicates preserved). Unmatched braces are ignored.
std::vector<std::string> extractPlaceholders(std::string_view text);

/// One locale's UTF-8 key -> text catalog, loaded from a flat JSON object.
class TranslationCatalog final {
public:
    /// Parses a JSON object of key -> string. Rejects invalid keys, empty
    /// values, duplicate keys, non-string values, nested structures and empty
    /// catalogs. On failure `out` is left unchanged.
    static bool loadFromJson(std::string_view json, TranslationCatalog* out,
                             std::string* errorOut = nullptr);
    static bool loadFromFile(const std::filesystem::path& path, TranslationCatalog* out,
                             std::string* errorOut = nullptr);

    bool contains(std::string_view key) const noexcept;
    /// Returns the text for `key`, or nullptr when absent.
    const std::string* find(std::string_view key) const noexcept;
    std::size_t size() const noexcept { return entries_.size(); }
    bool empty() const noexcept { return entries_.empty(); }
    const std::map<std::string, std::string>& entries() const noexcept { return entries_; }
    std::vector<std::string> keys() const;

private:
    std::map<std::string, std::string> entries_;
};

/// Compares a catalog against the fallback catalog: reports keys missing on
/// either side and `{placeholder}` mismatches for shared keys. Returns an
/// empty list when the catalogs are consistent.
std::vector<std::string> compareCatalogs(const TranslationCatalog& catalog,
                                         const TranslationCatalog& fallback,
                                         std::string_view catalogName = "catalog",
                                         std::string_view fallbackName = "fallback");

}  // namespace cw::localization
