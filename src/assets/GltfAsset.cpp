#include "assets/GltfAsset.h"

#include <cgltf.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <memory>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace cw::assets {
namespace {

struct CgltfDataDeleter {
    void operator()(cgltf_data* data) const noexcept {
        if (data != nullptr) {
            cgltf_free(data);
        }
    }
};

using CgltfDataPtr = std::unique_ptr<cgltf_data, CgltfDataDeleter>;

void setError(std::string* errorOut, const std::string& message) {
    if (errorOut != nullptr) {
        *errorOut = message;
    }
}

const char* resultToString(cgltf_result result) {
    switch (result) {
        case cgltf_result_success:
            return "success";
        case cgltf_result_data_too_short:
            return "data too short";
        case cgltf_result_unknown_format:
            return "unknown format";
        case cgltf_result_invalid_json:
            return "invalid JSON";
        case cgltf_result_invalid_gltf:
            return "invalid glTF";
        case cgltf_result_invalid_options:
            return "invalid options";
        case cgltf_result_file_not_found:
            return "file not found";
        case cgltf_result_io_error:
            return "I/O error";
        case cgltf_result_out_of_memory:
            return "out of memory";
        case cgltf_result_legacy_gltf:
            return "legacy glTF 1.0 is not supported";
        default:
            return "unknown error";
    }
}

glm::quat quatFromGlmVec4(const glm::vec4& v) {
    // glTF stores rotation as (x, y, z, w); glm::quat takes (w, x, y, z).
    return glm::quat(v.w, v.x, v.y, v.z);
}

glm::vec4 vec4FromQuat(const glm::quat& q) {
    return glm::vec4(q.x, q.y, q.z, q.w);
}

glm::quat normalizeQuat(const glm::quat& q) {
    const float length = glm::length(q);
    if (length <= 1.0e-8f) {
        return glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    }
    return q / length;
}

glm::vec4 slerpQuat(const glm::vec4& a, const glm::vec4& b, float t) {
    glm::quat qa = normalizeQuat(quatFromGlmVec4(a));
    glm::quat qb = normalizeQuat(quatFromGlmVec4(b));
    float dot = qa.w * qb.w + qa.x * qb.x + qa.y * qb.y + qa.z * qb.z;
    if (dot < 0.0f) {
        qb = -qb;
        dot = -dot;
    }
    if (dot > 0.9995f) {
        glm::quat mixed(qa.w + (qb.w - qa.w) * t, qa.x + (qb.x - qa.x) * t,
                        qa.y + (qb.y - qa.y) * t, qa.z + (qb.z - qa.z) * t);
        return vec4FromQuat(normalizeQuat(mixed));
    }
    const float theta = std::acos(std::clamp(dot, -1.0f, 1.0f));
    const float sinTheta = std::sin(theta);
    const float w0 = std::sin((1.0f - t) * theta) / sinTheta;
    const float w1 = std::sin(t * theta) / sinTheta;
    return vec4FromQuat(normalizeQuat(glm::quat(qa.w * w0 + qb.w * w1, qa.x * w0 + qb.x * w1,
                                                qa.y * w0 + qb.y * w1,
                                                qa.z * w0 + qb.z * w1)));
}

glm::vec4 lerpVec4(const glm::vec4& a, const glm::vec4& b, float t) {
    return a + (b - a) * t;
}

std::string safeName(const char* name, const char* fallbackPrefix, std::size_t index) {
    if (name != nullptr && name[0] != '\0') {
        return std::string(name);
    }
    return std::string(fallbackPrefix) + std::to_string(index);
}

bool readVec4(const cgltf_accessor* accessor, cgltf_size index, glm::vec4* out) {
    float values[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    if (!cgltf_accessor_read_float(accessor, index, values, 4)) {
        return false;
    }
    *out = glm::vec4(values[0], values[1], values[2], values[3]);
    return true;
}

struct ImportOutput {
    std::vector<Mesh> meshes;
    std::vector<Node> nodes;
    std::vector<Animation> animations;
};

bool importCgltf(cgltf_data* parsed, ImportOutput* out, std::string* errorOut) {
    // Build meshes (one entry per triangle primitive).
    for (cgltf_size meshIndex = 0; meshIndex < parsed->meshes_count; ++meshIndex) {
        const cgltf_mesh& gltfMesh = parsed->meshes[meshIndex];
        const std::string meshName =
            safeName(gltfMesh.name, "mesh_", static_cast<std::size_t>(meshIndex));

        for (cgltf_size primIndex = 0; primIndex < gltfMesh.primitives_count; ++primIndex) {
            const cgltf_primitive& primitive = gltfMesh.primitives[primIndex];
            if (primitive.type != cgltf_primitive_type_triangles &&
                primitive.type != cgltf_primitive_type_invalid) {
                continue;
            }

            const cgltf_accessor* positionAccessor =
                cgltf_find_accessor(&primitive, cgltf_attribute_type_position, 0);
            if (positionAccessor == nullptr || positionAccessor->count == 0) {
                continue;
            }

            Mesh mesh;
            mesh.name = meshName;
            mesh.sourceMeshIndex = static_cast<int>(meshIndex);

            const cgltf_accessor* normalAccessor =
                cgltf_find_accessor(&primitive, cgltf_attribute_type_normal, 0);
            const cgltf_accessor* texCoordAccessor =
                cgltf_find_accessor(&primitive, cgltf_attribute_type_texcoord, 0);
            const cgltf_accessor* colorAccessor =
                cgltf_find_accessor(&primitive, cgltf_attribute_type_color, 0);
            const cgltf_accessor* accentAccessor =
                cgltf_find_accessor(&primitive, cgltf_attribute_type_color, 1);
            mesh.hasVertexColor = colorAccessor != nullptr;

            mesh.vertices.resize(positionAccessor->count);
            for (cgltf_size v = 0; v < positionAccessor->count; ++v) {
                Vertex& vertex = mesh.vertices[v];
                glm::vec4 value;
                if (!readVec4(positionAccessor, v, &value)) {
                    setError(errorOut,
                             "failed to read POSITION data for mesh '" + meshName + "'");
                    return false;
                }
                vertex.position = glm::vec3(value.x, value.y, value.z);

                if (normalAccessor != nullptr && v < normalAccessor->count &&
                    readVec4(normalAccessor, v, &value)) {
                    vertex.normal = glm::vec3(value.x, value.y, value.z);
                }
                if (texCoordAccessor != nullptr && v < texCoordAccessor->count &&
                    readVec4(texCoordAccessor, v, &value)) {
                    vertex.texCoord = glm::vec2(value.x, value.y);
                }
                if (colorAccessor != nullptr && v < colorAccessor->count &&
                    readVec4(colorAccessor, v, &value)) {
                    vertex.color = value;
                }
                if (accentAccessor != nullptr && v < accentAccessor->count &&
                    readVec4(accentAccessor, v, &value)) {
                    vertex.accent = value;
                }
            }

            if (primitive.indices != nullptr) {
                mesh.indices.resize(primitive.indices->count);
                for (cgltf_size i = 0; i < primitive.indices->count; ++i) {
                    mesh.indices[i] = static_cast<std::uint32_t>(
                        cgltf_accessor_read_index(primitive.indices, i));
                }
            } else {
                mesh.indices.resize(positionAccessor->count);
                for (std::size_t i = 0; i < mesh.indices.size(); ++i) {
                    mesh.indices[i] = static_cast<std::uint32_t>(i);
                }
            }
            if (mesh.indices.size() < 3 || (mesh.indices.size() % 3) != 0) {
                continue;
            }
            const bool indicesInRange =
                std::all_of(mesh.indices.begin(), mesh.indices.end(),
                            [&](std::uint32_t index) { return index < mesh.vertices.size(); });
            if (!indicesInRange) {
                continue;
            }

            if (primitive.material != nullptr) {
                const cgltf_material& material = *primitive.material;
                mesh.materialIndex = static_cast<int>(primitive.material - parsed->materials);
                mesh.materialName = safeName(material.name, "material_",
                                             static_cast<std::size_t>(mesh.materialIndex));
                if (material.has_pbr_metallic_roughness) {
                    const cgltf_float* factor = material.pbr_metallic_roughness.base_color_factor;
                    mesh.baseColor = glm::vec4(factor[0], factor[1], factor[2], factor[3]);
                    mesh.hasTexture =
                        material.pbr_metallic_roughness.base_color_texture.texture != nullptr;
                    mesh.roughness = material.pbr_metallic_roughness.roughness_factor;
                }
                mesh.emissive = glm::vec3(material.emissive_factor[0],
                                          material.emissive_factor[1],
                                          material.emissive_factor[2]);
                if (material.has_emissive_strength) {
                    mesh.emissive *= material.emissive_strength.emissive_strength;
                }
            }

            out->meshes.push_back(std::move(mesh));
        }
    }

    // Build nodes.
    out->nodes.resize(parsed->nodes_count);
    for (cgltf_size nodeIndex = 0; nodeIndex < parsed->nodes_count; ++nodeIndex) {
        const cgltf_node& gltfNode = parsed->nodes[nodeIndex];
        Node& node = out->nodes[nodeIndex];
        node.name = safeName(gltfNode.name, "node_", static_cast<std::size_t>(nodeIndex));
        if (gltfNode.parent != nullptr) {
            node.parent = static_cast<int>(cgltf_node_index(parsed, gltfNode.parent));
        }
        if (gltfNode.has_translation) {
            node.translation = glm::vec3(gltfNode.translation[0], gltfNode.translation[1],
                                         gltfNode.translation[2]);
        }
        if (gltfNode.has_rotation) {
            node.rotation = normalizeQuat(
                glm::quat(gltfNode.rotation[3], gltfNode.rotation[0], gltfNode.rotation[1],
                          gltfNode.rotation[2]));
        }
        if (gltfNode.has_scale) {
            node.scale = glm::vec3(gltfNode.scale[0], gltfNode.scale[1], gltfNode.scale[2]);
        }
        if (gltfNode.has_matrix) {
            node.useMatrix = true;
            // glTF and GLM both store matrices column-major.
            std::memcpy(&node.localMatrix[0][0], gltfNode.matrix, sizeof(float) * 16);
        }
        if (gltfNode.mesh != nullptr) {
            const int sourceMesh = static_cast<int>(cgltf_mesh_index(parsed, gltfNode.mesh));
            for (std::size_t m = 0; m < out->meshes.size(); ++m) {
                if (out->meshes[m].sourceMeshIndex == sourceMesh) {
                    node.primitives.push_back(static_cast<int>(m));
                }
            }
        }
    }

    // Build animations.
    for (cgltf_size animIndex = 0; animIndex < parsed->animations_count; ++animIndex) {
        const cgltf_animation& gltfAnim = parsed->animations[animIndex];
        Animation animation;
        animation.name =
            safeName(gltfAnim.name, "animation_", static_cast<std::size_t>(animIndex));

        for (cgltf_size channelIndex = 0; channelIndex < gltfAnim.channels_count;
             ++channelIndex) {
            const cgltf_animation_channel& gltfChannel = gltfAnim.channels[channelIndex];
            if (gltfChannel.sampler == nullptr || gltfChannel.target_node == nullptr) {
                continue;
            }

            AnimationPath path;
            switch (gltfChannel.target_path) {
                case cgltf_animation_path_type_translation:
                    path = AnimationPath::Translation;
                    break;
                case cgltf_animation_path_type_rotation:
                    path = AnimationPath::Rotation;
                    break;
                case cgltf_animation_path_type_scale:
                    path = AnimationPath::Scale;
                    break;
                default:
                    continue;  // Morph target weights are not supported yet.
            }

            const cgltf_animation_sampler& gltfSampler = *gltfChannel.sampler;
            if (gltfSampler.input == nullptr || gltfSampler.output == nullptr) {
                continue;
            }
            const cgltf_accessor* inputAccessor = gltfSampler.input;
            const cgltf_accessor* outputAccessor = gltfSampler.output;
            if (inputAccessor->count == 0) {
                continue;
            }

            AnimationChannel channel;
            channel.node = static_cast<int>(cgltf_node_index(parsed, gltfChannel.target_node));
            channel.path = path;
            switch (gltfSampler.interpolation) {
                case cgltf_interpolation_type_step:
                    channel.interpolation = AnimationInterpolation::Step;
                    break;
                case cgltf_interpolation_type_cubic_spline:
                    channel.interpolation = AnimationInterpolation::CubicSpline;
                    break;
                case cgltf_interpolation_type_linear:
                default:
                    channel.interpolation = AnimationInterpolation::Linear;
                    break;
            }

            channel.times.resize(inputAccessor->count);
            for (cgltf_size k = 0; k < inputAccessor->count; ++k) {
                float time = 0.0f;
                cgltf_accessor_read_float(inputAccessor, k, &time, 1);
                channel.times[k] = time;
            }
            if (channel.times.empty()) {
                continue;
            }
            animation.duration = std::max(animation.duration, channel.times.back());

            const std::size_t valuesPerKey =
                channel.interpolation == AnimationInterpolation::CubicSpline ? 3u : 1u;
            const cgltf_size expectedValues = inputAccessor->count * valuesPerKey;
            if (outputAccessor->count < expectedValues) {
                continue;
            }
            channel.values.resize(static_cast<std::size_t>(expectedValues));
            bool readOk = true;
            for (cgltf_size k = 0; k < expectedValues; ++k) {
                glm::vec4 value;
                if (!readVec4(outputAccessor, k, &value)) {
                    readOk = false;
                    break;
                }
                if (path != AnimationPath::Rotation) {
                    value.w = 0.0f;
                }
                channel.values[static_cast<std::size_t>(k)] = value;
            }
            if (!readOk) {
                continue;
            }
            animation.channels.push_back(std::move(channel));
        }

        out->animations.push_back(std::move(animation));
    }

    return true;
}

}  // namespace

GltfAsset::~GltfAsset() = default;

void GltfAsset::clear() noexcept {
    meshes_.clear();
    nodes_.clear();
    animations_.clear();
    restPose_.clear();
    valid_ = false;
}

glm::vec4 GltfAsset::defaultValue(AnimationPath path) noexcept {
    switch (path) {
        case AnimationPath::Translation:
            return glm::vec4(0.0f, 0.0f, 0.0f, 0.0f);
        case AnimationPath::Rotation:
            return glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
        case AnimationPath::Scale:
            return glm::vec4(1.0f, 1.0f, 1.0f, 0.0f);
    }
    return glm::vec4(0.0f);
}

bool GltfAsset::loadFromFile(const std::filesystem::path& path, std::string* errorOut) {
    clear();

    cgltf_options options = {};
    options.type = cgltf_file_type_invalid;

    cgltf_data* rawData = nullptr;
    const std::string pathString = path.string();
    cgltf_result result = cgltf_parse_file(&options, pathString.c_str(), &rawData);
    if (result != cgltf_result_success) {
        setError(errorOut, "failed to parse '" + pathString + "': " + resultToString(result));
        return false;
    }
    CgltfDataPtr data(rawData);

    result = cgltf_load_buffers(&options, data.get(), pathString.c_str());
    if (result != cgltf_result_success) {
        setError(errorOut,
                 "failed to load buffers for '" + pathString + "': " + resultToString(result));
        return false;
    }

    ImportOutput imported;
    if (!importCgltf(data.get(), &imported, errorOut)) {
        clear();
        return false;
    }
    meshes_ = std::move(imported.meshes);
    nodes_ = std::move(imported.nodes);
    animations_ = std::move(imported.animations);
    updateWorldMatrices();
    restPose_ = nodes_;
    valid_ = true;
    return true;
}

bool GltfAsset::loadFromMemory(const void* data, std::size_t size, const char* basePath,
                               std::string* errorOut) {
    clear();
    if (data == nullptr || size == 0) {
        setError(errorOut, "empty glTF data");
        return false;
    }

    cgltf_options options = {};
    options.type = cgltf_file_type_invalid;

    cgltf_data* rawData = nullptr;
    cgltf_result result = cgltf_parse(&options, data, size, &rawData);
    if (result != cgltf_result_success) {
        setError(errorOut, std::string("failed to parse glTF data: ") + resultToString(result));
        return false;
    }
    CgltfDataPtr parsed(rawData);

    result = cgltf_load_buffers(&options, parsed.get(), basePath);
    if (result != cgltf_result_success) {
        setError(errorOut, std::string("failed to load glTF buffers: ") + resultToString(result));
        return false;
    }

    ImportOutput imported;
    if (!importCgltf(parsed.get(), &imported, errorOut)) {
        clear();
        return false;
    }
    meshes_ = std::move(imported.meshes);
    nodes_ = std::move(imported.nodes);
    animations_ = std::move(imported.animations);
    updateWorldMatrices();
    restPose_ = nodes_;
    valid_ = true;
    return true;
}

namespace {

float loopedLocalTime(const Animation& animation, float timeSeconds) {
    if (animation.duration > 0.0f && std::isfinite(timeSeconds)) {
        float localTime = std::fmod(timeSeconds, animation.duration);
        if (localTime < 0.0f) {
            localTime += animation.duration;
        }
        return localTime;
    }
    return 0.0f;
}

void applyChannels(const Animation& animation, float localTime, std::vector<Node>& nodes) {
    for (const AnimationChannel& channel : animation.channels) {
        if (channel.node < 0 || static_cast<std::size_t>(channel.node) >= nodes.size()) {
            continue;
        }
        Node& node = nodes[static_cast<std::size_t>(channel.node)];
        const glm::vec4 sampled = GltfAsset::sampleChannel(channel, localTime);
        switch (channel.path) {
            case AnimationPath::Translation:
                node.translation = glm::vec3(sampled.x, sampled.y, sampled.z);
                node.useMatrix = false;
                break;
            case AnimationPath::Rotation:
                node.rotation = normalizeQuat(quatFromGlmVec4(sampled));
                node.useMatrix = false;
                break;
            case AnimationPath::Scale:
                node.scale = glm::vec3(sampled.x, sampled.y, sampled.z);
                node.useMatrix = false;
                break;
        }
    }
}

}  // namespace

void GltfAsset::evaluateAnimation(int animationIndex, float timeSeconds) {
    if (nodes_.empty()) {
        return;
    }
    if (animationIndex < 0 || static_cast<std::size_t>(animationIndex) >= animations_.size()) {
        nodes_ = restPose_;
        updateWorldMatrices();
        return;
    }

    nodes_ = restPose_;
    const Animation& animation = animations_[static_cast<std::size_t>(animationIndex)];
    applyChannels(animation, loopedLocalTime(animation, timeSeconds), nodes_);
    updateWorldMatrices();
}

void GltfAsset::evaluateAllAnimations(float timeSeconds) {
    if (nodes_.empty()) {
        return;
    }
    nodes_ = restPose_;
    for (const Animation& animation : animations_) {
        applyChannels(animation, loopedLocalTime(animation, timeSeconds), nodes_);
    }
    updateWorldMatrices();
}

void GltfAsset::updateWorldMatrices() {
    const int count = static_cast<int>(nodes_.size());
    std::vector<std::uint8_t> state(nodes_.size(), 0);

    std::function<void(int)> visit = [&](int index) {
        if (index < 0 || index >= count) {
            return;
        }
        const std::size_t slot = static_cast<std::size_t>(index);
        if (state[slot] != 0) {
            return;  // Already computed, or cycle guard: keep previous result.
        }
        state[slot] = 1;

        Node& node = nodes_[slot];
        if (!node.useMatrix) {
            const glm::mat4 translate = glm::translate(glm::mat4(1.0f), node.translation);
            const glm::mat4 rotate = glm::mat4_cast(node.rotation);
            const glm::mat4 scale = glm::scale(glm::mat4(1.0f), node.scale);
            node.localMatrix = translate * rotate * scale;
        }

        if (node.parent >= 0 && node.parent < count) {
            visit(node.parent);
            node.worldMatrix =
                nodes_[static_cast<std::size_t>(node.parent)].worldMatrix * node.localMatrix;
        } else {
            node.worldMatrix = node.localMatrix;
        }
        state[slot] = 2;
    };

    for (int i = 0; i < count; ++i) {
        visit(i);
    }
}

glm::vec4 GltfAsset::sampleChannel(const AnimationChannel& channel, float timeSeconds) {
    const std::size_t keyCount = channel.times.size();
    const std::size_t valuesPerKey =
        channel.interpolation == AnimationInterpolation::CubicSpline ? 3u : 1u;
    if (keyCount == 0 || channel.values.size() < keyCount * valuesPerKey) {
        return defaultValue(channel.path);
    }

    const auto valueAt = [&](std::size_t key) -> glm::vec4 {
        const std::size_t base = key * valuesPerKey;
        if (channel.interpolation == AnimationInterpolation::CubicSpline) {
            return channel.values[base + 1];  // In-tangent, value, out-tangent.
        }
        return channel.values[base];
    };

    if (timeSeconds <= channel.times.front()) {
        return valueAt(0);
    }
    if (timeSeconds >= channel.times.back()) {
        return valueAt(keyCount - 1);
    }

    // Find the segment [i - 1, i] that contains timeSeconds.
    const auto it = std::upper_bound(channel.times.begin(), channel.times.end(), timeSeconds);
    std::size_t i = static_cast<std::size_t>(it - channel.times.begin());
    if (i == 0) {
        i = 1;
    }
    i = std::min(i, keyCount - 1);
    const std::size_t keyA = i - 1;
    const std::size_t keyB = i;

    const float t0 = channel.times[keyA];
    const float t1 = channel.times[keyB];
    const float dt = t1 - t0;
    if (dt <= 0.0f) {
        return valueAt(keyA);
    }
    const float t = std::clamp((timeSeconds - t0) / dt, 0.0f, 1.0f);

    switch (channel.interpolation) {
        case AnimationInterpolation::Step:
            return valueAt(keyA);
        case AnimationInterpolation::Linear: {
            const glm::vec4 a = valueAt(keyA);
            const glm::vec4 b = valueAt(keyB);
            if (channel.path == AnimationPath::Rotation) {
                return slerpQuat(a, b, t);
            }
            return lerpVec4(a, b, t);
        }
        case AnimationInterpolation::CubicSpline: {
            const std::size_t baseA = keyA * 3;
            const std::size_t baseB = keyB * 3;
            const glm::vec4 p0 = channel.values[baseA + 1];
            const glm::vec4 m0 = channel.values[baseA + 2] * dt;
            const glm::vec4 p1 = channel.values[baseB + 1];
            const glm::vec4 m1 = channel.values[baseB + 0] * dt;
            const float t2 = t * t;
            const float t3 = t2 * t;
            const float h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
            const float h10 = t3 - 2.0f * t2 + t;
            const float h01 = -2.0f * t3 + 3.0f * t2;
            const float h11 = t3 - t2;
            const glm::vec4 result = p0 * h00 + m0 * h10 + p1 * h01 + m1 * h11;
            if (channel.path == AnimationPath::Rotation) {
                return vec4FromQuat(normalizeQuat(quatFromGlmVec4(result)));
            }
            return result;
        }
    }
    return valueAt(keyA);
}

}  // namespace cw::assets
