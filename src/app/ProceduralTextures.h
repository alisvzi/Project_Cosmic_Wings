#pragma once

#include <cstdint>
#include <vector>

namespace cw::app {

/// Procedural RGBA8 textures shared by the showcase and gameplay scenes.
/// Keeping them generated means the game needs no binary art files.
std::vector<std::uint8_t> makeShipTexture(int width, int height);
std::vector<std::uint8_t> makeGlowTexture(int size);

}  // namespace cw::app
