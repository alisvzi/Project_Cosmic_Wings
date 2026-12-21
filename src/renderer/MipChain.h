#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace cw::renderer {

/// Number of mip levels in a full chain for a width x height texture:
/// 1 + floor(log2(max(width, height))), minimum 1.
int mipLevelCount(int width, int height) noexcept;

/// Total byte size of the RGBA8 mip chain (all levels, tightly packed).
std::size_t mipChainBytes(int width, int height) noexcept;

/// Builds a full RGBA8 mip chain for `pixels` (width * height * 4 bytes,
/// row-major, top-left first) into `out`: level 0 is a copy of the source and
/// every following level is half the size (each dimension clamped to >= 1)
/// produced with an alpha-weighted box filter, so transparent texels do not
/// bleed dark fringes into sprite edges. Returns false on invalid arguments.
bool buildMipChainRGBA8(int width, int height, const std::uint8_t* pixels,
                        std::vector<std::uint8_t>& out);

}  // namespace cw::renderer
