#include "renderer/MeshRenderer.h"

#include <bgfx/bgfx.h>

#include <algorithm>
#include <cstring>

namespace cw::renderer {
namespace {

void setError(std::string* errorOut, const std::string& message) {
    if (errorOut != nullptr) {
        *errorOut = message;
    }
}

/// GPU-ready interleaved vertex (matches the built-in mesh shader inputs).
struct GpuVertex {
    float x;
    float y;
    float z;
    float nx;
    float ny;
    float nz;
    float u;
    float v;
    float r;
    float g;
    float b;
    float a;
    float ar;
    float ag;
    float ab;
    float aa;
};
static_assert(sizeof(GpuVertex) == 64, "unexpected GpuVertex padding");

bgfx::VertexLayout meshVertexLayout() {
    bgfx::VertexLayout layout;
    layout.begin()
        .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Normal, 3, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Color1, 4, bgfx::AttribType::Float)
        .end();
    return layout;
}

}  // namespace

MeshRenderer::~MeshRenderer() {
    shutdown();
}

bool MeshRenderer::initialize(const assets::GltfAsset& asset, std::string* errorOut) {
    if (initialized_) {
        return true;
    }
    shutdown();
    meshes_.clear();
    meshes_.resize(asset.meshes().size());

    const bgfx::VertexLayout layout = meshVertexLayout();
    for (std::size_t i = 0; i < asset.meshes().size(); ++i) {
        const assets::Mesh& mesh = asset.meshes()[i];
        GpuMesh& gpu = meshes_[i];
        if (mesh.vertices.empty() || mesh.indices.empty()) {
            continue;
        }

        std::vector<GpuVertex> packed(mesh.vertices.size());
        for (std::size_t v = 0; v < mesh.vertices.size(); ++v) {
            const assets::Vertex& src = mesh.vertices[v];
            GpuVertex& dst = packed[v];
            dst.x = src.position.x;
            dst.y = src.position.y;
            dst.z = src.position.z;
            dst.nx = src.normal.x;
            dst.ny = src.normal.y;
            dst.nz = src.normal.z;
            dst.u = src.texCoord.x;
            dst.v = src.texCoord.y;
            dst.r = src.color.r;
            dst.g = src.color.g;
            dst.b = src.color.b;
            dst.a = src.color.a;
            dst.ar = src.accent.r;
            dst.ag = src.accent.g;
            dst.ab = src.accent.b;
            dst.aa = src.accent.a;
        }

        gpu.vertexBuffer =
            bgfx::createVertexBuffer(
                bgfx::copy(packed.data(),
                           static_cast<std::uint32_t>(packed.size() * sizeof(GpuVertex))),
                layout)
                .idx;
        if (gpu.vertexBuffer == 0xFFFF) {
            setError(errorOut, "failed to create mesh vertex buffer for '" + mesh.name + "'");
            shutdown();
            return false;
        }

        gpu.indexBuffer =
            bgfx::createIndexBuffer(
                bgfx::copy(mesh.indices.data(),
                           static_cast<std::uint32_t>(mesh.indices.size() * sizeof(std::uint32_t))),
                BGFX_BUFFER_INDEX32)
                .idx;
        if (gpu.indexBuffer == 0xFFFF) {
            setError(errorOut, "failed to create mesh index buffer for '" + mesh.name + "'");
            shutdown();
            return false;
        }
        gpu.indexCount = static_cast<std::uint32_t>(mesh.indices.size());
    }

    drawCalls_ = 0;
    initialized_ = true;
    return true;
}

void MeshRenderer::shutdown() noexcept {
    for (GpuMesh& gpu : meshes_) {
        if (gpu.vertexBuffer != 0xFFFF) {
            bgfx::destroy(bgfx::VertexBufferHandle{gpu.vertexBuffer});
            gpu.vertexBuffer = 0xFFFF;
        }
        if (gpu.indexBuffer != 0xFFFF) {
            bgfx::destroy(bgfx::IndexBufferHandle{gpu.indexBuffer});
            gpu.indexBuffer = 0xFFFF;
        }
    }
    meshes_.clear();
    drawCalls_ = 0;
    initialized_ = false;
}

void MeshRenderer::render(std::uint8_t viewId, const ShaderHandles& shaders,
                          const assets::GltfAsset& asset, const Texture& texture,
                          const glm::mat4& rootTransform, const MeshRenderParams& params) {
    if (!initialized_ || !asset.isValid() || !texture.isValid()) {
        return;
    }

    // bgfx clears transient submit state after every bgfx::submit(), so the
    // uniforms, texture binding and render state must be set for each draw.
    const glm::vec3 light = glm::normalize(glm::vec3(0.35f, 0.6f, 0.72f));
    const float lightDir[4] = {light.x, light.y, light.z, 0.38f};  // w = ambient
    const float rim[4] = {params.rimColor.r, params.rimColor.g, params.rimColor.b,
                          params.rimColor.w};
    const float params2[4] = {params.timeSeconds, params.blinkStrength, params.celBands,
                              params.specularGain};
    const float accent[4] = {params.accent.r, params.accent.g, params.accent.b, params.accent.w};

    drawCalls_ = 0;
    for (const assets::Node& node : asset.nodes()) {
        for (int primitiveIndex : node.primitives) {
            if (primitiveIndex < 0 ||
                static_cast<std::size_t>(primitiveIndex) >= meshes_.size() ||
                static_cast<std::size_t>(primitiveIndex) >= asset.meshes().size()) {
                continue;
            }
            const GpuMesh& gpu = meshes_[static_cast<std::size_t>(primitiveIndex)];
            if (gpu.indexCount == 0) {
                continue;
            }
            const assets::Mesh& mesh = asset.meshes()[static_cast<std::size_t>(primitiveIndex)];

            // Meshes without a paint-colour channel take their gloss from the
            // material roughness (u_meshColor.a); authored paint meshes keep
            // their per-vertex gloss (COLOR_0.a) and pass a neutral 1.0.
            glm::vec3 baseRgb = glm::vec3(mesh.baseColor);
            glm::vec3 emRgb = mesh.emissive;
            // Trim and lamp materials follow the player accent colour, so P2's
            // Raptor gets amber strips and lamps instead of P1's cyan.
            const bool accentTint =
                params.accent.w > 0.5f &&
                (mesh.materialName.rfind("Blue_", 0) == 0 ||
                 mesh.materialName.rfind("Lamp_", 0) == 0);
            if (accentTint) {
                const float basePeak = std::max({baseRgb.r, baseRgb.g, baseRgb.b});
                const float emPeak = std::max({emRgb.r, emRgb.g, emRgb.b});
                baseRgb = glm::vec3(params.accent) * basePeak;
                emRgb = glm::vec3(params.accent) * emPeak;
            }
            const float gloss = mesh.hasVertexColor
                                    ? 1.0f
                                    : std::clamp(1.0f - mesh.roughness, 0.0f, 1.0f);
            const float color[4] = {baseRgb.r, baseRgb.g, baseRgb.b, gloss};
            const float emissive[4] = {emRgb.r, emRgb.g, emRgb.b, params.emissiveGain};
            const glm::mat4 model = rootTransform * node.worldMatrix;
            bgfx::setTransform(&model[0][0]);
            bgfx::setUniform(bgfx::UniformHandle{shaders.meshColorUniform}, color);
            bgfx::setUniform(bgfx::UniformHandle{shaders.meshLightDirUniform}, lightDir);
            bgfx::setUniform(bgfx::UniformHandle{shaders.meshEmissiveUniform}, emissive);
            bgfx::setUniform(bgfx::UniformHandle{shaders.meshParamsUniform}, rim);
            bgfx::setUniform(bgfx::UniformHandle{shaders.meshParams2Uniform}, params2);
            bgfx::setUniform(bgfx::UniformHandle{shaders.meshAccentUniform}, accent);
            bgfx::setTexture(0, bgfx::UniformHandle{shaders.samplerUniform},
                             bgfx::TextureHandle{texture.id()});
            bgfx::setVertexBuffer(0, bgfx::VertexBufferHandle{gpu.vertexBuffer});
            bgfx::setIndexBuffer(bgfx::IndexBufferHandle{gpu.indexBuffer}, 0, gpu.indexCount);
            bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_WRITE_Z |
                           BGFX_STATE_DEPTH_TEST_LESS);
            bgfx::submit(viewId, bgfx::ProgramHandle{shaders.meshProgram});
            ++drawCalls_;
        }
    }
}

}  // namespace cw::renderer
