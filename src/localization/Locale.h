#pragma once

#include <cstddef>
#include <optional>
#include <string_view>

namespace cw::localization {

/// Supported locales. `en` is English (LTR); `fa` is Persian/Farsi (RTL).
enum class Locale {
    En = 0,
    Fa = 1,
};

/// Base text direction for a locale or a shaped paragraph.
enum class Direction {
    Ltr = 0,
    Rtl = 1,
};

inline constexpr std::size_t kLocaleCount = 2;

constexpr Locale defaultLocale() noexcept {
    return Locale::En;
}

constexpr Locale fallbackLocaleDefault() noexcept {
    return Locale::En;
}

/// Stable code used in file paths (`assets/localization/<code>/strings.json`),
/// config files and command line flags.
constexpr std::string_view localeCode(Locale locale) noexcept {
    return locale == Locale::Fa ? "fa" : "en";
}

constexpr Direction localeDirection(Locale locale) noexcept {
    return locale == Locale::Fa ? Direction::Rtl : Direction::Ltr;
}

constexpr std::string_view directionName(Direction direction) noexcept {
    return direction == Direction::Rtl ? "rtl" : "ltr";
}

/// Parses "en"/"fa" case-insensitively; returns nullopt for unknown codes.
std::optional<Locale> localeFromCode(std::string_view code) noexcept;

/// All supported locales in a stable order (En, Fa).
constexpr Locale localeAt(std::size_t index) noexcept {
    return index == 1 ? Locale::Fa : Locale::En;
}

}  // namespace cw::localization
