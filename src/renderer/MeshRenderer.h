#pragma once

#include "assets/GltfAsset.h"
#include "renderer/ShaderLibrary.h"
#include "renderer/Texture.h"

#include <cstdint>
#include <string>
#include <vector>

#include <glm/glm.hpp>

namespace cw::renderer {

/// Uploads CPU glTF meshes to GPU buffers and submits every node primitive
/// with the built-in mesh shader (directional light, base colour, optional
/// texture). No bgfx types appear in this interface.
class MeshRenderer final {
public:
    MeshRenderer() = default;
    ~MeshRenderer();

    MeshRenderer(const MeshRenderer&) = delete;
    MeshRenderer& operator=(const MeshRenderer&) = delete;

    /// Creates GPU buffers for every mesh in the asset. The asset must stay
    /// alive for the lifetime of the renderer.
    bool initialize(const assets::GltfAsset& asset, std::string* errorOut = nullptr);
    void shutdown() noexcept;
    bool isInitialized() const noexcept { return initialized_; }

    /// Draws all mesh primitives attached to nodes using the current node
    /// world matrices (run GltfAsset::evaluateAnimation first). `texture` is
    /// bound to the material sampler; pass a white texture for untextured
    /// meshes. `rootTransform` places the model in world space.
    void render(std::uint8_t viewId, const ShaderHandles& shaders,
                const assets::GltfAsset& asset, const Texture& texture,
                const glm::mat4& rootTransform = glm::mat4(1.0f));

    std::uint32_t drawCalls() const noexcept { return drawCalls_; }

private:
    struct GpuMesh {
        std::uint16_t vertexBuffer = 0xFFFF;
        std::uint16_t indexBuffer = 0xFFFF;
        std::uint32_t indexCount = 0;
    };

    std::vector<GpuMesh> meshes_;
    std::uint32_t drawCalls_ = 0;
    bool initialized_ = false;
};

}  // namespace cw::renderer
