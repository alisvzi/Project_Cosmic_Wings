#pragma once

#include <filesystem>
#include <vector>

namespace cw::app {

/// Resolves an asset path (e.g. "assets/fonts/Oxanium.ttf") against the
/// working directory and its parents, so the executable works both from the
/// repository root and from the build directory. Returns an empty path when
/// nothing exists.
std::filesystem::path findAssetPath(const std::filesystem::path& relative);

/// Same search as findAssetPath(), restricted to directories.
std::filesystem::path findAssetDirectory(const std::filesystem::path& relative);

/// Default font stack in priority order: the Latin primary face (Oxanium)
/// followed by the Persian/Arabic fallback face (Vazirmatn). Empty when the
/// font files cannot be found.
std::vector<std::filesystem::path> defaultFontFiles();

}  // namespace cw::app
