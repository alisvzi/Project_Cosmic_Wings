#include "renderer/Texture.h"

#include "renderer/MipChain.h"

#include <bgfx/bgfx.h>

#if defined(COSMIC_WINGS_HAVE_BIMG)
#include <bimg/bimg.h>
#include <bimg/decode.h>
#include <bx/allocator.h>
#include <bx/error.h>
#endif

#include <fstream>
#include <vector>

namespace cw::renderer {
namespace {

// Clamp addressing and default (linear) filtering: bgfx defaults min/mag/mip
// filters to linear, so pairing these flags with a mip chain gives trilinear
// sampling without extra sampler state.
constexpr std::uint64_t kTextureFlags = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;

void setError(std::string* errorOut, const std::string& message) {
    if (errorOut != nullptr) {
        *errorOut = message;
    }
}

}  // namespace

Texture::~Texture() {
    destroy();
}

Texture::Texture(Texture&& other) noexcept
    : id_(other.id_), width_(other.width_), height_(other.height_), mipLevels_(other.mipLevels_) {
    other.id_ = kInvalidId;
    other.width_ = 0;
    other.height_ = 0;
    other.mipLevels_ = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this != &other) {
        destroy();
        id_ = other.id_;
        width_ = other.width_;
        height_ = other.height_;
        mipLevels_ = other.mipLevels_;
        other.id_ = kInvalidId;
        other.width_ = 0;
        other.height_ = 0;
        other.mipLevels_ = 0;
    }
    return *this;
}

void Texture::destroy() noexcept {
    if (id_ != kInvalidId) {
        bgfx::destroy(bgfx::TextureHandle{id_});
        id_ = kInvalidId;
    }
    width_ = 0;
    height_ = 0;
    mipLevels_ = 0;
}

bool Texture::createRGBA8(int width, int height, const std::uint8_t* pixels,
                          std::string* errorOut) {
    destroy();
    if (width <= 0 || height <= 0 || pixels == nullptr) {
        setError(errorOut, "invalid RGBA8 texture parameters");
        return false;
    }

    std::vector<std::uint8_t> chain;
    if (!buildMipChainRGBA8(width, height, pixels, chain)) {
        setError(errorOut, "failed to build RGBA8 mip chain");
        return false;
    }
    const bgfx::Memory* memory = bgfx::copy(chain.data(), static_cast<std::uint32_t>(chain.size()));
    const bgfx::TextureHandle handle = bgfx::createTexture2D(
        static_cast<std::uint16_t>(width), static_cast<std::uint16_t>(height), true, 1,
        bgfx::TextureFormat::RGBA8, kTextureFlags, memory);
    if (!bgfx::isValid(handle)) {
        setError(errorOut, "bgfx::createTexture2D failed");
        return false;
    }

    id_ = handle.idx;
    width_ = width;
    height_ = height;
    mipLevels_ = mipLevelCount(width, height);
    return true;
}

bool Texture::createMutableRGBA8(int width, int height, std::string* errorOut) {
    destroy();
    if (width <= 0 || height <= 0) {
        setError(errorOut, "invalid RGBA8 texture parameters");
        return false;
    }
    const bgfx::TextureHandle handle = bgfx::createTexture2D(
        static_cast<std::uint16_t>(width), static_cast<std::uint16_t>(height), false, 1,
        bgfx::TextureFormat::RGBA8, kTextureFlags, nullptr);
    if (!bgfx::isValid(handle)) {
        setError(errorOut, "bgfx::createTexture2D (mutable) failed");
        return false;
    }
    id_ = handle.idx;
    width_ = width;
    height_ = height;
    return true;
}

bool Texture::updateRGBA8(const std::uint8_t* pixels, std::string* errorOut) {
    if (id_ == kInvalidId || width_ <= 0 || height_ <= 0) {
        setError(errorOut, "no texture to update");
        return false;
    }
    if (pixels == nullptr) {
        setError(errorOut, "invalid RGBA8 texture parameters");
        return false;
    }
    const std::uint32_t pitch = static_cast<std::uint32_t>(width_) * 4u;
    const std::uint32_t size = pitch * static_cast<std::uint32_t>(height_);
    const bgfx::Memory* memory = bgfx::copy(pixels, size);
    bgfx::updateTexture2D(bgfx::TextureHandle{id_}, 0, 0, 0, 0,
                          static_cast<std::uint16_t>(width_),
                          static_cast<std::uint16_t>(height_), memory,
                          static_cast<std::uint16_t>(pitch));
    return true;
}

bool Texture::loadFromMemory(const void* data, std::size_t size, std::string* errorOut) {
#if defined(COSMIC_WINGS_HAVE_BIMG)
    destroy();
    if (data == nullptr || size == 0) {
        setError(errorOut, "empty image data");
        return false;
    }
    if (size > 0xFFFFFFFFu) {
        setError(errorOut, "image data too large");
        return false;
    }

    bx::DefaultAllocator allocator;
    bx::Error error;
    bimg::ImageContainer* image = bimg::imageParse(
        &allocator, data, static_cast<std::uint32_t>(size), bimg::TextureFormat::RGBA8, &error);
    if (image == nullptr) {
        std::string message = "image decode failed";
        if (!error.isOk()) {
            message += ": ";
            message += error.getMessage().getCPtr();
        }
        setError(errorOut, message);
        return false;
    }

    const bool ok = createRGBA8(static_cast<int>(image->m_width),
                                static_cast<int>(image->m_height),
                                static_cast<const std::uint8_t*>(image->m_data), errorOut);
    bimg::imageFree(image);
    return ok;
#else
    (void)data;
    (void)size;
    setError(errorOut, "image decoding requires bimg (bgfx built from source)");
    return false;
#endif
}

bool Texture::loadFromFile(const std::filesystem::path& path, std::string* errorOut) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        setError(errorOut, "cannot open texture file: " + path.string());
        return false;
    }
    const std::streamsize size = file.tellg();
    if (size <= 0) {
        setError(errorOut, "texture file is empty: " + path.string());
        return false;
    }
    file.seekg(0, std::ios::beg);

    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    if (!file.read(reinterpret_cast<char*>(bytes.data()), size)) {
        setError(errorOut, "cannot read texture file: " + path.string());
        return false;
    }
    return loadFromMemory(bytes.data(), bytes.size(), errorOut);
}

}  // namespace cw::renderer
