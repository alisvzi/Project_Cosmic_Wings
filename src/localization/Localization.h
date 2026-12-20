#pragma once

#include "localization/Catalog.h"
#include "localization/Locale.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace cw::localization {

struct LocalizationDiagnostics {
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    bool ok() const noexcept { return errors.empty(); }
};

/// Runtime localization service: owns one catalog per supported locale, the
/// active locale, fallback lookup, `{placeholder}` formatting and catalog
/// validation. Switching locale is a pure in-memory swap — no restart, no
/// SDL3/bgfx dependency (only `core::Log` for missing-key diagnostics).
class Localization final {
public:
    Localization() = default;

    /// Loads every supported locale from `<directory>/<code>/strings.json`
    /// (en, fa). Returns true when at least one catalog loaded; missing or
    /// malformed catalogs are reported through `diagnostics`.
    bool loadFromDirectory(const std::filesystem::path& directory,
                           LocalizationDiagnostics* diagnostics = nullptr);

    /// Installs an already-loaded catalog (e.g. built in tests).
    bool loadCatalog(Locale locale, TranslationCatalog catalog);
    bool loadCatalogFromJson(Locale locale, std::string_view json,
                             std::string* errorOut = nullptr);
    bool loadCatalogFromFile(Locale locale, const std::filesystem::path& path,
                             std::string* errorOut = nullptr);

    bool hasCatalog(Locale locale) const noexcept;
    const TranslationCatalog* catalog(Locale locale) const noexcept;

    /// Switches the active locale at runtime. Fails (leaving the current
    /// locale untouched) when that locale has no catalog loaded.
    bool setLocale(Locale locale);
    bool setLocaleFromCode(std::string_view code);

    Locale locale() const noexcept { return locale_; }
    std::string_view localeCode() const noexcept { return localization::localeCode(locale_); }
    Direction direction() const noexcept { return localeDirection(locale_); }
    bool isRtl() const noexcept { return direction() == Direction::Rtl; }

    Locale fallbackLocale() const noexcept { return fallback_; }
    void setFallbackLocale(Locale locale) noexcept { fallback_ = locale; }

    /// Active catalog text, else fallback catalog text, else the key itself.
    /// Unknown keys are recorded once in `missingKeys()` and logged as warnings.
    std::string_view translate(std::string_view key);

    /// `translate(key)` with `{name}` placeholders substituted. Placeholders
    /// without a matching argument are left untouched so gaps are visible.
    std::string format(std::string_view key,
                       std::initializer_list<std::pair<std::string_view, std::string_view>> args);

    /// Side-effect-free lookup (never logs or records missing keys).
    std::string_view lookup(std::string_view key) const noexcept;

    /// Validates loaded catalogs against the fallback catalog: missing keys in
    /// either direction and `{placeholder}` mismatches.
    std::vector<std::string> validate() const;

    const std::vector<std::string>& missingKeys() const noexcept { return missingKeys_; }
    /// Incremented on every effective locale switch; lets renderers/UI caches
    /// detect that translated text must be re-shaped.
    std::uint64_t generation() const noexcept { return generation_; }
    const std::vector<Locale>& availableLocales() const noexcept { return available_; }

private:
    static constexpr std::size_t indexOf(Locale locale) noexcept {
        return locale == Locale::Fa ? 1u : 0u;
    }

    std::array<TranslationCatalog, kLocaleCount> catalogs_{};
    std::array<bool, kLocaleCount> loaded_{false, false};
    std::vector<Locale> available_;
    Locale locale_ = Locale::En;
    Locale fallback_ = Locale::En;
    std::vector<std::string> missingKeys_;
    std::uint64_t generation_ = 0;
};

}  // namespace cw::localization
