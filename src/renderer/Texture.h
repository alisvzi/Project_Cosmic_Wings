#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

namespace cw::renderer {

/// Owns a 2D GPU texture. The header is free of bgfx types so gameplay and
/// scene code can hold textures without including bgfx.
class Texture final {
public:
    static constexpr std::uint16_t kInvalidId = 0xFFFF;

    Texture() = default;
    ~Texture();

    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    bool isValid() const noexcept { return id_ != kInvalidId; }
    std::uint16_t id() const noexcept { return id_; }
    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }
    /// Number of mip levels uploaded with the texture (0 = no mip chain).
    int mipLevels() const noexcept { return mipLevels_; }

    /// Decodes an image file (PNG, JPEG, TGA, BMP, ...) and uploads RGBA8.
    /// Requires the build to have bimg (true when bgfx comes from source).
    bool loadFromFile(const std::filesystem::path& path, std::string* errorOut = nullptr);

    /// Decodes an encoded image from memory and uploads RGBA8.
    bool loadFromMemory(const void* data, std::size_t size, std::string* errorOut = nullptr);

    /// Uploads raw RGBA8 pixels (width * height * 4 bytes, row-major, top-left first)
    /// together with a full box-filtered mip chain so the sampler can use
    /// trilinear filtering (crisp at high resolution, shimmer-free when small).
    bool createRGBA8(int width, int height, const std::uint8_t* pixels,
                     std::string* errorOut = nullptr);

    /// Creates an empty, mutable RGBA8 texture that can be refreshed in place
    /// with updateRGBA8() (bgfx textures created with pixel data are immutable).
    bool createMutableRGBA8(int width, int height, std::string* errorOut = nullptr);

    /// Updates an existing RGBA8 texture in place (same dimensions). Keeps the
    /// GPU handle stable so draws already submitted this frame keep sampling a
    /// valid texture (used by the dynamic glyph atlas).
    bool updateRGBA8(const std::uint8_t* pixels, std::string* errorOut = nullptr);

    void destroy() noexcept;

private:
    std::uint16_t id_ = kInvalidId;
    int width_ = 0;
    int height_ = 0;
    int mipLevels_ = 0;
};

}  // namespace cw::renderer
