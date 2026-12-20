#include "localization/Locale.h"

#include <cctype>

namespace cw::localization {

std::optional<Locale> localeFromCode(std::string_view code) noexcept {
    if (code.size() != 2) {
        return std::nullopt;
    }
    const char c0 = static_cast<char>(std::tolower(static_cast<unsigned char>(code[0])));
    const char c1 = static_cast<char>(std::tolower(static_cast<unsigned char>(code[1])));
    if (c0 == 'e' && c1 == 'n') {
        return Locale::En;
    }
    if (c0 == 'f' && c1 == 'a') {
        return Locale::Fa;
    }
    return std::nullopt;
}

}  // namespace cw::localization
