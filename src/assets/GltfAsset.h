#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace cw::assets {

/// Interleaved CPU mesh vertex produced from a glTF primitive.
/// COLOR_0 carries the paint colour; its alpha is the surface gloss used by
/// fs_mesh (0 = matte, 1 = mirror-like). COLOR_1 (`accent`) is an optional
/// second channel read by fs_mesh for the player-coloured parts of the ship:
/// x = accent tint weight (takes the player accent colour), y = lamp blink
/// weight, z = lamp blink phase (0..1), w = emissive pulse weight.
struct Vertex {
    glm::vec3 position{0.0f, 0.0f, 0.0f};
    glm::vec3 normal{0.0f, 0.0f, 1.0f};
    glm::vec2 texCoord{0.0f, 0.0f};
    glm::vec4 color{1.0f, 1.0f, 1.0f, 1.0f};
    glm::vec4 accent{0.0f, 0.0f, 0.0f, 0.0f};
};

/// One triangle primitive with its material parameters.
struct Mesh {
    std::string name;
    std::string materialName;
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    glm::vec4 baseColor{1.0f, 1.0f, 1.0f, 1.0f};
    /// Material emissive factor (rgb, scaled by KHR_materials_emissive_strength).
    glm::vec3 emissive{0.0f, 0.0f, 0.0f};
    /// Material roughness factor (0 = mirror, 1 = matte). Used as the gloss
    /// source for meshes that carry no COLOR_0 vertex channel.
    float roughness = 1.0f;
    /// True when the primitive provides a COLOR_0 accessor (paint colour in
    /// rgb, gloss in a). Authored paint-colour meshes override roughness.
    bool hasVertexColor = false;
    int materialIndex = -1;
    int sourceMeshIndex = -1;
    bool hasTexture = false;
};

struct Node {
    std::string name;
    int parent = -1;
    /// Indices into GltfAsset::meshes() of all primitives attached to this node.
    std::vector<int> primitives;

    glm::vec3 translation{0.0f, 0.0f, 0.0f};
    /// Quaternion stored as (w, x, y, z) following glm::quat's constructor order.
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f, 1.0f, 1.0f};

    /// When true the node's authored matrix is used instead of TRS.
    bool useMatrix = false;
    glm::mat4 localMatrix{1.0f};
    glm::mat4 worldMatrix{1.0f};
};

enum class AnimationPath {
    Translation,
    Rotation,
    Scale,
};

enum class AnimationInterpolation {
    Linear,
    Step,
    CubicSpline,
};

/// A single animated TRS channel targeting one node.
/// `values` stores vec4 components: (x, y, z, 0) for translation/scale and
/// (x, y, z, w) for rotation. For cubic splines each keyframe stores three
/// consecutive vec4s: in-tangent, value, out-tangent.
struct AnimationChannel {
    int node = -1;
    AnimationPath path = AnimationPath::Translation;
    AnimationInterpolation interpolation = AnimationInterpolation::Linear;
    std::vector<float> times;
    std::vector<glm::vec4> values;
};

struct Animation {
    std::string name;
    float duration = 0.0f;
    std::vector<AnimationChannel> channels;
};

/// CPU-side glTF 2.0 asset: meshes, node hierarchy and TRS animations.
/// Uses cgltf for parsing; does not touch bgfx or SDL. Textures referenced by
/// materials are not loaded here (see docs/ASSET_PIPELINE.md).
class GltfAsset final {
public:
    GltfAsset() = default;
    ~GltfAsset();

    GltfAsset(const GltfAsset&) = delete;
    GltfAsset& operator=(const GltfAsset&) = delete;
    GltfAsset(GltfAsset&&) noexcept = default;
    GltfAsset& operator=(GltfAsset&&) noexcept = default;

    /// Loads a .gltf or .glb file (external buffers and images are resolved
    /// relative to the file path).
    bool loadFromFile(const std::filesystem::path& path, std::string* errorOut = nullptr);

    /// Parses glTF/GLB bytes from memory. Embedded data URIs work without a
    /// base path; external buffer URIs resolve relative to basePath.
    bool loadFromMemory(const void* data, std::size_t size, const char* basePath = nullptr,
                        std::string* errorOut = nullptr);

    void clear() noexcept;

    bool isValid() const noexcept { return valid_; }
    const std::vector<Mesh>& meshes() const noexcept { return meshes_; }
    const std::vector<Node>& nodes() const noexcept { return nodes_; }
    const std::vector<Animation>& animations() const noexcept { return animations_; }

    /// Samples an animation at timeSeconds (looped to the clip duration) into
    /// node transforms, then recomputes world matrices. An out-of-range index
    /// resets every node to its rest pose.
    void evaluateAnimation(int animationIndex, float timeSeconds);

    /// Samples EVERY clip at timeSeconds (each looped to its own duration) on
    /// top of the rest pose and recomputes world matrices once, so multi-clip
    /// assets (e.g. six FX clips driving separate nodes) play simultaneously.
    void evaluateAllAnimations(float timeSeconds);

    /// Recomputes Node::worldMatrix from TRS / authored matrices.
    void updateWorldMatrices();

    /// Samples a channel at an absolute clip time (clamped to its time range).
    static glm::vec4 sampleChannel(const AnimationChannel& channel, float timeSeconds);

    /// Default value for a path (identity rotation, unit scale, zero translation).
    static glm::vec4 defaultValue(AnimationPath path) noexcept;

private:
    std::vector<Mesh> meshes_;
    std::vector<Node> nodes_;
    std::vector<Animation> animations_;
    std::vector<Node> restPose_;
    bool valid_ = false;
};

}  // namespace cw::assets
