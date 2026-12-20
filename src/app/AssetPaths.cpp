#include "app/AssetPaths.h"

namespace cw::app {
namespace {

constexpr const char* kSearchPrefixes[] = {"", "../", "../../"};

}  // namespace

std::filesystem::path findAssetPath(const std::filesystem::path& relative) {
    for (const char* prefix : kSearchPrefixes) {
        const std::filesystem::path candidate = std::filesystem::path(prefix) / relative;
        std::error_code error;
        if (std::filesystem::exists(candidate, error)) {
            return candidate;
        }
    }
    return {};
}

std::filesystem::path findAssetDirectory(const std::filesystem::path& relative) {
    for (const char* prefix : kSearchPrefixes) {
        const std::filesystem::path candidate = std::filesystem::path(prefix) / relative;
        std::error_code error;
        if (std::filesystem::is_directory(candidate, error)) {
            return candidate;
        }
    }
    return {};
}

std::vector<std::filesystem::path> defaultFontFiles() {
    std::vector<std::filesystem::path> fonts;
    const std::filesystem::path latin = findAssetPath("assets/fonts/Oxanium.ttf");
    if (!latin.empty()) {
        fonts.push_back(latin);
    }
    const std::filesystem::path persian = findAssetPath("assets/fonts/Vazirmatn-Regular.ttf");
    if (!persian.empty()) {
        fonts.push_back(persian);
    }
    return fonts;
}

}  // namespace cw::app
