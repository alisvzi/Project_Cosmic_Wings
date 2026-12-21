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

/// White pickup silhouettes tinted per pickup at draw time (Phase 6): the
/// Star Core orb, the Beacon crate body and the Beacon ribbon cross.
enum class PickupShape {
    StarCore,
    BeaconBox,
    BeaconRibbon,
};

/// Procedural RGBA8 textures shared by the showcase and gameplay scenes.
/// Keeping them generated means the game needs no binary art files.
std::vector<std::uint8_t> makeShipTexture(int width, int height);
std::vector<std::uint8_t> makeGlowTexture(int size);
std::vector<std::uint8_t> makeEnemyTexture(EnemyShape shape, int width, int height);
std::vector<std::uint8_t> makePickupTexture(PickupShape shape, int size);

}  // namespace cw::app
