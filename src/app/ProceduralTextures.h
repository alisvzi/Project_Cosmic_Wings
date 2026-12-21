#pragma once

#include <cstdint>
#include <vector>

namespace cw::app {

/// Enemy silhouettes rendered with procedural textures (Phase 5).
enum class EnemyShape {
    Drone,
    Weaver,
    Lancer,
};

/// Procedural RGBA8 textures shared by the showcase and gameplay scenes.
/// Keeping them generated means the game needs no binary art files.
std::vector<std::uint8_t> makeShipTexture(int width, int height);
std::vector<std::uint8_t> makeGlowTexture(int size);
std::vector<std::uint8_t> makeEnemyTexture(EnemyShape shape, int width, int height);

}  // namespace cw::app
