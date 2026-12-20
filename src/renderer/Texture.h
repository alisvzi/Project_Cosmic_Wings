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

    /// Decodes an image file (PNG, JPEG, TGA, BMP, ...) and uploads RGBA8.
    /// Requires the build to have bimg (true when bgfx comes from source).
    bool loadFromFile(const std::filesystem::path& path, std::string* errorOut = nullptr);

    /// Decodes an encoded image from memory and uploads RGBA8.
    bool loadFromMemory(const void* data, std::size_t size, std::string* errorOut = nullptr);

    /// Uploads raw RGBA8 pixels (width * height * 4 bytes, row-major, top-left first).
    bool createRGBA8(int width, int height, const std::uint8_t* pixels,
                     std::string* errorOut = nullptr);

    void destroy() noexcept;

private:
    std::uint16_t id_ = kInvalidId;
    int width_ = 0;
    int height_ = 0;
};

}  // namespace cw::renderer
