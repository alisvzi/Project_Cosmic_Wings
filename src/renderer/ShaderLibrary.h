#pragma once

#include <cstdint>
#include <string>

namespace cw::renderer {

/// Opaque bgfx handles (16-bit indices) exposed without bgfx headers.
struct ShaderHandles {
    std::uint16_t samplerUniform = 0xFFFF;

    std::uint16_t spriteProgram = 0xFFFF;
    std::uint16_t spriteParamsUniform = 0xFFFF;

    std::uint16_t backgroundProgram = 0xFFFF;
    std::uint16_t bgParamsUniform = 0xFFFF;

    std::uint16_t meshProgram = 0xFFFF;
    std::uint16_t meshColorUniform = 0xFFFF;
    std::uint16_t meshLightDirUniform = 0xFFFF;
};

/// Creates and owns the built-in shader programs from embedded binaries.
class ShaderLibrary final {
public:
    ShaderLibrary() = default;
    ~ShaderLibrary();

    ShaderLibrary(const ShaderLibrary&) = delete;
    ShaderLibrary& operator=(const ShaderLibrary&) = delete;

    bool initialize(std::string* errorOut = nullptr);
    void shutdown() noexcept;
    bool isInitialized() const noexcept { return initialized_; }

    const ShaderHandles& handles() const noexcept { return handles_; }

private:
    ShaderHandles handles_{};
    bool initialized_ = false;
};

}  // namespace cw::renderer
