#pragma once

#include "assets/GltfAsset.h"
#include "renderer/ShaderLibrary.h"
#include "renderer/Texture.h"

#include <cstdint>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace cw::renderer {

/// Per-submission shading parameters for the mesh pipeline (see fs_mesh.sc).
/// The defaults are a neutral lit surface: no accent tint, a faint rim, smooth
/// diffuse, no blinking lamps - what the DemoScene showcase expects.
struct MeshRenderParams {
    glm::vec4 accent{1.0f, 1.0f, 1.0f, 0.0f};     // rgb player accent colour, w tint strength
    glm::vec4 rimColor{1.0f, 1.0f, 1.0f, 0.25f};  // rgb rim light colour, w rim strength
    float emissiveGain = 1.0f;   // multiplies the material emissive factor
    float blinkStrength = 0.0f;  // 0 = lamps steady, 1 = full on/off blink (COLOR_1.y)
    float celBands = 0.0f;       // 0 = smooth diffuse, else luminance bands (e.g. 4)
    float specularGain = 0.8f;   // gloss highlight strength (COLOR_0.a = gloss)
    float timeSeconds = 0.0f;    // drives lamp blink and emissive pulse
    float ambient = 0.38f;       // hemisphere ambient weight (0 = key light only)
    bool showFlames = true;      // false hides FX_Thruster_* / FX_PodJet_* plumes
};

/// Model matrix placing a mesh-authored ship (nose +Y, right +X, top +Z) at
/// `position`: yaw around Z, pitch around X, then bank (roll) around Y. This
/// keeps the 2.5D sprite conventions - strafing right rolls the right wing
/// away from the camera, pitching up tips the nose towards it - but as a real
/// 3D rotation of the hull.
inline glm::mat4 meshShipRootTransform(const glm::vec2& position, float bank, float pitch, float yaw,
                                       float depth = 0.0f) noexcept {
    const glm::mat4 rotation =
        glm::rotate(glm::mat4(1.0f), yaw, glm::vec3(0.0f, 0.0f, 1.0f)) *
        glm::rotate(glm::mat4(1.0f), pitch, glm::vec3(1.0f, 0.0f, 0.0f)) *
        glm::rotate(glm::mat4(1.0f), bank, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 result = rotation;
    result[3] = glm::vec4(position.x, position.y, depth, 1.0f);
    return result;
}

/// Uploads CPU glTF meshes to GPU buffers and submits every node primitive
/// with the built-in mesh shader (key light + hemisphere ambient, optional
/// cel bands, gloss specular, fresnel rim, accent tint and emissive lamps).
/// No bgfx types appear in this interface.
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
    void render(std::uint8_t viewId, const ShaderHandles& shaders, const assets::GltfAsset& asset,
                const Texture& texture, const glm::mat4& rootTransform = glm::mat4(1.0f),
                const MeshRenderParams& params = {});

    std::uint32_t drawCalls() const noexcept { return drawCalls_; }

private:
    struct GpuMesh {
        std::uint16_t vertexBuffer = 0xFFFF;
        std::uint16_t indexBuffer = 0xFFFF;
        std::uint32_t indexCount = 0;
        float opacity = 1.0f;   // material baseColor alpha (glass, plumes, halos)
        bool unlit = false;     // emissive-only FX material (no diffuse/spec/rim)
        bool blended = false;   // opacity < 1: drawn after opaque meshes, no Z write
    };

    std::vector<GpuMesh> meshes_;
    std::uint32_t drawCalls_ = 0;
    bool initialized_ = false;
};

}  // namespace cw::renderer
