#include <gtest/gtest.h>

#include "assets/GltfAsset.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include <glm/gtc/constants.hpp>

using namespace cw::assets;

namespace {

std::string base64Encode(const std::vector<std::uint8_t>& bytes) {
    static constexpr char kTable[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((bytes.size() + 2) / 3) * 4);
    for (std::size_t i = 0; i < bytes.size(); i += 3) {
        const std::uint32_t b0 = bytes[i];
        const std::uint32_t b1 = (i + 1 < bytes.size()) ? bytes[i + 1] : 0;
        const std::uint32_t b2 = (i + 2 < bytes.size()) ? bytes[i + 2] : 0;
        const std::uint32_t triple = (b0 << 16) | (b1 << 8) | b2;
        out += kTable[(triple >> 18) & 0x3F];
        out += kTable[(triple >> 12) & 0x3F];
        out += (i + 1 < bytes.size()) ? kTable[(triple >> 6) & 0x3F] : '=';
        out += (i + 2 < bytes.size()) ? kTable[triple & 0x3F] : '=';
    }
    return out;
}

void appendFloats(std::vector<std::uint8_t>& out, std::initializer_list<float> values) {
    for (float value : values) {
        std::uint8_t raw[sizeof(float)];
        std::memcpy(raw, &value, sizeof(float));
        out.insert(out.end(), raw, raw + sizeof(float));
    }
}

/// Minimal glTF with an indexed triangle, a parent/child node hierarchy and a
/// linear translation animation on the child node.
std::string makeTriangleGltf() {
    std::vector<std::uint8_t> buffer;
    // 0..35: positions (3 * vec3)
    appendFloats(buffer, {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f});
    // 36..41: indices (3 * uint16) + 2 bytes padding
    const std::uint16_t indices[3] = {0, 1, 2};
    const auto* indexBytes = reinterpret_cast<const std::uint8_t*>(indices);
    buffer.insert(buffer.end(), indexBytes, indexBytes + sizeof(indices));
    buffer.push_back(0);
    buffer.push_back(0);
    // 44..51: animation input times (2 floats)
    appendFloats(buffer, {0.0f, 1.0f});
    // 52..75: animation output translations (2 * vec3)
    appendFloats(buffer, {0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f});

    const std::string encoded = base64Encode(buffer);
    return std::string(R"GLTF({
  "asset": {"version": "2.0", "generator": "cosmic_wings_tests"},
  "scene": 0,
  "scenes": [{"nodes": [0]}],
  "nodes": [
    {"name": "root", "translation": [1.0, 2.0, 0.0], "children": [1]},
    {"name": "child", "mesh": 0, "scale": [2.0, 2.0, 2.0]}
  ],
  "meshes": [{
    "name": "triangle",
    "primitives": [{
      "attributes": {"POSITION": 0},
      "indices": 1,
      "material": 0
    }]
  }],
  "materials": [{
    "name": "hull",
    "pbrMetallicRoughness": {"baseColorFactor": [0.2, 0.4, 0.6, 1.0]}
  }],
  "animations": [{
    "name": "slide",
    "channels": [{"sampler": 0, "target": {"node": 1, "path": "translation"}}],
    "samplers": [{"input": 2, "output": 3, "interpolation": "LINEAR"}]
  }],
  "accessors": [
    {"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3",
     "min": [0.0, 0.0, 0.0], "max": [1.0, 1.0, 0.0]},
    {"bufferView": 1, "componentType": 5123, "count": 3, "type": "SCALAR"},
    {"bufferView": 2, "componentType": 5126, "count": 2, "type": "SCALAR",
     "min": [0.0], "max": [1.0]},
    {"bufferView": 3, "componentType": 5126, "count": 2, "type": "VEC3"}
  ],
  "bufferViews": [
    {"buffer": 0, "byteOffset": 0, "byteLength": 36, "target": 34962},
    {"buffer": 0, "byteOffset": 36, "byteLength": 6, "target": 34963},
    {"buffer": 0, "byteOffset": 44, "byteLength": 8},
    {"buffer": 0, "byteOffset": 52, "byteLength": 24}
  ],
  "buffers": [{
    "byteLength": 76,
    "uri": "data:application/octet-stream;base64,)GLTF" +
           encoded + "\"\n  }]\n}");
}

constexpr float kEpsilon = 1.0e-5f;

/// Triangle with COLOR_0 (paint + gloss) and COLOR_1 (accent / lamp controls)
/// plus an emissive material carrying KHR_materials_emissive_strength.
std::string makeEmissiveTriangleGltf() {
    std::vector<std::uint8_t> buffer;
    // 0..35: positions (3 * vec3)
    appendFloats(buffer, {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f});
    // 36..83: COLOR_0 (3 * vec4: paint rgb, gloss in alpha)
    appendFloats(buffer, {0.2f, 0.3f, 0.4f, 0.75f, 0.2f, 0.3f, 0.4f, 0.75f, 0.2f, 0.3f, 0.4f,
                          0.75f});
    // 84..131: COLOR_1 (3 * vec4: accent tint, blink weight, phase, pulse)
    appendFloats(buffer, {1.0f, 0.5f, 0.25f, 0.125f, 1.0f, 0.5f, 0.25f, 0.125f, 1.0f, 0.5f, 0.25f,
                          0.125f});
    // 132..137: indices (3 * uint16) + 2 bytes padding
    const std::uint16_t indices[3] = {0, 1, 2};
    const auto* indexBytes = reinterpret_cast<const std::uint8_t*>(indices);
    buffer.insert(buffer.end(), indexBytes, indexBytes + sizeof(indices));
    buffer.push_back(0);
    buffer.push_back(0);

    const std::string encoded = base64Encode(buffer);
    return std::string(R"GLTF({
  "asset": {"version": "2.0", "generator": "cosmic_wings_tests"},
  "extensionsUsed": ["KHR_materials_emissive_strength"],
  "scene": 0,
  "scenes": [{"nodes": [0]}],
  "nodes": [{"name": "lamp", "mesh": 0}],
  "meshes": [{
    "name": "lamp",
    "primitives": [{
      "attributes": {"POSITION": 0, "COLOR_0": 1, "COLOR_1": 2},
      "indices": 3,
      "material": 0
    }]
  }],
  "materials": [{
    "name": "lamp",
    "pbrMetallicRoughness": {"baseColorFactor": [0.1, 0.1, 0.1, 1.0]},
    "emissiveFactor": [1.0, 0.5, 0.25],
    "extensions": {"KHR_materials_emissive_strength": {"emissiveStrength": 2.0}}
  }],
  "accessors": [
    {"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3",
     "min": [0.0, 0.0, 0.0], "max": [1.0, 1.0, 0.0]},
    {"bufferView": 1, "componentType": 5126, "count": 3, "type": "VEC4"},
    {"bufferView": 2, "componentType": 5126, "count": 3, "type": "VEC4"},
    {"bufferView": 3, "componentType": 5123, "count": 3, "type": "SCALAR"}
  ],
  "bufferViews": [
    {"buffer": 0, "byteOffset": 0, "byteLength": 36, "target": 34962},
    {"buffer": 0, "byteOffset": 36, "byteLength": 48, "target": 34962},
    {"buffer": 0, "byteOffset": 84, "byteLength": 48, "target": 34962},
    {"buffer": 0, "byteOffset": 132, "byteLength": 6, "target": 34963}
  ],
  "buffers": [{
    "byteLength": 140,
    "uri": "data:application/octet-stream;base64,)GLTF" +
           encoded + "\"\n  }]\n}");
}

}  // namespace

TEST(GltfAsset, LoadsMeshHierarchyAndMaterial) {
    const std::string json = makeTriangleGltf();
    GltfAsset asset;
    std::string error;
    ASSERT_TRUE(asset.loadFromMemory(json.data(), json.size(), nullptr, &error)) << error;
    EXPECT_TRUE(asset.isValid());

    ASSERT_EQ(asset.meshes().size(), 1u);
    const Mesh& mesh = asset.meshes()[0];
    EXPECT_EQ(mesh.name, "triangle");
    EXPECT_EQ(mesh.materialName, "hull");
    ASSERT_EQ(mesh.vertices.size(), 3u);
    ASSERT_EQ(mesh.indices.size(), 3u);
    EXPECT_FLOAT_EQ(mesh.vertices[1].position.x, 1.0f);
    EXPECT_FLOAT_EQ(mesh.vertices[2].position.y, 1.0f);
    EXPECT_FLOAT_EQ(mesh.baseColor.r, 0.2f);
    EXPECT_FLOAT_EQ(mesh.baseColor.b, 0.6f);
    EXPECT_FALSE(mesh.hasTexture);

    ASSERT_EQ(asset.nodes().size(), 2u);
    EXPECT_EQ(asset.nodes()[0].name, "root");
    EXPECT_EQ(asset.nodes()[1].parent, 0);
    ASSERT_EQ(asset.nodes()[1].primitives.size(), 1u);
    EXPECT_EQ(asset.nodes()[1].primitives[0], 0);

    // World = translate(1, 2, 0) * scale(2)
    const glm::mat4& world = asset.nodes()[1].worldMatrix;
    EXPECT_NEAR(world[3][0], 1.0f, kEpsilon);
    EXPECT_NEAR(world[3][1], 2.0f, kEpsilon);
    EXPECT_NEAR(world[0][0], 2.0f, kEpsilon);
    EXPECT_NEAR(world[1][1], 2.0f, kEpsilon);
}

TEST(GltfAsset, ReadsEmissiveAndAccentChannels) {
    const std::string json = makeEmissiveTriangleGltf();
    GltfAsset asset;
    std::string error;
    ASSERT_TRUE(asset.loadFromMemory(json.data(), json.size(), nullptr, &error)) << error;
    ASSERT_EQ(asset.meshes().size(), 1u);
    const Mesh& mesh = asset.meshes()[0];

    // COLOR_0 alpha carries the surface gloss used by fs_mesh.
    ASSERT_EQ(mesh.vertices.size(), 3u);
    EXPECT_FLOAT_EQ(mesh.vertices[0].color.r, 0.2f);
    EXPECT_FLOAT_EQ(mesh.vertices[0].color.g, 0.3f);
    EXPECT_FLOAT_EQ(mesh.vertices[0].color.b, 0.4f);
    EXPECT_FLOAT_EQ(mesh.vertices[0].color.a, 0.75f);

    // COLOR_1 is the optional accent / lamp control channel.
    EXPECT_FLOAT_EQ(mesh.vertices[0].accent.x, 1.0f);
    EXPECT_FLOAT_EQ(mesh.vertices[0].accent.y, 0.5f);
    EXPECT_FLOAT_EQ(mesh.vertices[0].accent.z, 0.25f);
    EXPECT_FLOAT_EQ(mesh.vertices[0].accent.w, 0.125f);

    // Emissive factor is scaled by KHR_materials_emissive_strength.
    EXPECT_NEAR(mesh.emissive.r, 2.0f, kEpsilon);
    EXPECT_NEAR(mesh.emissive.g, 1.0f, kEpsilon);
    EXPECT_NEAR(mesh.emissive.b, 0.5f, kEpsilon);
    EXPECT_FLOAT_EQ(mesh.baseColor.r, 0.1f);
    EXPECT_TRUE(mesh.hasVertexColor);
}

TEST(GltfAsset, MaterialRoughnessFeedsGlossWhenNoVertexColors) {
    std::string json = makeTriangleGltf();
    GltfAsset plain;
    std::string error;
    ASSERT_TRUE(plain.loadFromMemory(json.data(), json.size(), nullptr, &error)) << error;
    ASSERT_EQ(plain.meshes().size(), 1u);
    // No COLOR_0 channel: gloss comes from the material roughness (default 1).
    EXPECT_FALSE(plain.meshes()[0].hasVertexColor);
    EXPECT_FLOAT_EQ(plain.meshes()[0].roughness, 1.0f);

    const std::string needle =
        "\"pbrMetallicRoughness\": {\"baseColorFactor\": [0.2, 0.4, 0.6, 1.0]}";
    const std::size_t pos = json.find(needle);
    ASSERT_NE(pos, std::string::npos);
    json.replace(pos, needle.size(),
                 "\"pbrMetallicRoughness\": {\"baseColorFactor\": [0.2, 0.4, 0.6, 1.0], "
                 "\"roughnessFactor\": 0.25}");
    GltfAsset rough;
    ASSERT_TRUE(rough.loadFromMemory(json.data(), json.size(), nullptr, &error)) << error;
    ASSERT_EQ(rough.meshes().size(), 1u);
    EXPECT_NEAR(rough.meshes()[0].roughness, 0.25f, kEpsilon);
    EXPECT_FALSE(rough.meshes()[0].hasVertexColor);
}

TEST(GltfAsset, EvaluateAllAnimationsPlaysEveryClipTogether) {
    std::string json = makeTriangleGltf();
    const std::string needle =
        "  \"animations\": [{\n"
        "    \"name\": \"slide\",\n"
        "    \"channels\": [{\"sampler\": 0, \"target\": {\"node\": 1, \"path\": \"translation\"}}],\n"
        "    \"samplers\": [{\"input\": 2, \"output\": 3, \"interpolation\": \"LINEAR\"}]\n"
        "  }],\n";
    const std::size_t pos = json.find(needle);
    ASSERT_NE(pos, std::string::npos);
    json.replace(pos, needle.size(),
                 "  \"animations\": [{\n"
                 "    \"name\": \"slide\",\n"
                 "    \"channels\": [{\"sampler\": 0, \"target\": {\"node\": 1, \"path\": \"translation\"}}],\n"
                 "    \"samplers\": [{\"input\": 2, \"output\": 3, \"interpolation\": \"LINEAR\"}]\n"
                 "  }, {\n"
                 "    \"name\": \"lift\",\n"
                 "    \"channels\": [{\"sampler\": 0, \"target\": {\"node\": 0, \"path\": \"translation\"}}],\n"
                 "    \"samplers\": [{\"input\": 2, \"output\": 3, \"interpolation\": \"LINEAR\"}]\n"
                 "  }],\n");

    GltfAsset asset;
    std::string error;
    ASSERT_TRUE(asset.loadFromMemory(json.data(), json.size(), nullptr, &error)) << error;
    ASSERT_EQ(asset.animations().size(), 2u);

    // Both clips are sampled in one pass: node 0 (root) and node 1 (child)
    // both slide to x = 5 at t = 0.5.
    asset.evaluateAllAnimations(0.5f);
    EXPECT_NEAR(asset.nodes()[0].translation.x, 5.0f, 1.0e-4f);
    EXPECT_NEAR(asset.nodes()[1].translation.x, 5.0f, 1.0e-4f);
    // World matrices are recomputed once after all clips: the child origin is
    // parent translation + child translation (its own scale does not move it).
    EXPECT_NEAR(asset.nodes()[0].worldMatrix[3][0], 5.0f, 1.0e-3f);
    EXPECT_NEAR(asset.nodes()[1].worldMatrix[3][0], 10.0f, 1.0e-3f);

    // Each clip loops on its own duration.
    asset.evaluateAllAnimations(1.25f);
    EXPECT_NEAR(asset.nodes()[1].translation.x, 2.5f, 1.0e-4f);
}

TEST(GltfAsset, EvaluatesLoopingTranslationAnimation) {
    const std::string json = makeTriangleGltf();
    GltfAsset asset;
    std::string error;
    ASSERT_TRUE(asset.loadFromMemory(json.data(), json.size(), nullptr, &error)) << error;
    ASSERT_EQ(asset.animations().size(), 1u);
    EXPECT_EQ(asset.animations()[0].name, "slide");
    EXPECT_NEAR(asset.animations()[0].duration, 1.0f, kEpsilon);

    asset.evaluateAnimation(0, 0.5f);
    EXPECT_NEAR(asset.nodes()[1].translation.x, 5.0f, 1.0e-4f);
    EXPECT_NEAR(asset.nodes()[1].worldMatrix[3][0], 1.0f + 5.0f, 1.0e-4f);
    // Untouched channels keep their rest values.
    EXPECT_NEAR(asset.nodes()[1].scale.x, 2.0f, kEpsilon);

    // Time wraps modulo duration: 1.25s -> 0.25s -> x = 2.5.
    asset.evaluateAnimation(0, 1.25f);
    EXPECT_NEAR(asset.nodes()[1].translation.x, 2.5f, 1.0e-4f);

    // Out-of-range animation index restores the rest pose.
    asset.evaluateAnimation(99, 0.5f);
    EXPECT_NEAR(asset.nodes()[1].translation.x, 0.0f, kEpsilon);
    EXPECT_NEAR(asset.nodes()[1].worldMatrix[3][0], 1.0f, kEpsilon);
}

TEST(GltfAsset, SamplesStepAndCubicSplineChannels) {
    AnimationChannel stepChannel;
    stepChannel.path = AnimationPath::Translation;
    stepChannel.interpolation = AnimationInterpolation::Step;
    stepChannel.times = {0.0f, 1.0f};
    stepChannel.values = {glm::vec4(0.0f, 0.0f, 0.0f, 0.0f), glm::vec4(4.0f, 0.0f, 0.0f, 0.0f)};
    EXPECT_NEAR(GltfAsset::sampleChannel(stepChannel, 0.99f).x, 0.0f, kEpsilon);
    EXPECT_NEAR(GltfAsset::sampleChannel(stepChannel, 1.0f).x, 4.0f, kEpsilon);

    AnimationChannel cubicChannel;
    cubicChannel.path = AnimationPath::Translation;
    cubicChannel.interpolation = AnimationInterpolation::CubicSpline;
    cubicChannel.times = {0.0f, 1.0f};
    cubicChannel.values = {
        glm::vec4(0.0f), glm::vec4(0.0f, 0.0f, 0.0f, 0.0f), glm::vec4(0.0f),  // in, value, out
        glm::vec4(0.0f), glm::vec4(8.0f, 0.0f, 0.0f, 0.0f), glm::vec4(0.0f),
    };
    // Zero tangents: Hermite reduces to smoothstep(0.5) = 0.5 -> x = 4.
    EXPECT_NEAR(GltfAsset::sampleChannel(cubicChannel, 0.5f).x, 4.0f, 1.0e-4f);
    EXPECT_NEAR(GltfAsset::sampleChannel(cubicChannel, 0.25f).x, 8.0f * 0.15625f, 1.0e-4f);
}

TEST(GltfAsset, SlerpsRotationChannels) {
    AnimationChannel rotation;
    rotation.path = AnimationPath::Rotation;
    rotation.interpolation = AnimationInterpolation::Linear;
    rotation.times = {0.0f, 1.0f};
    const float halfAngle = glm::half_pi<float>() * 0.5f;
    rotation.values = {glm::vec4(0.0f, 0.0f, 0.0f, 1.0f),
                       glm::vec4(0.0f, 0.0f, std::sin(halfAngle), std::cos(halfAngle))};

    const glm::vec4 mid = GltfAsset::sampleChannel(rotation, 0.5f);
    const float expected = glm::half_pi<float>() * 0.25f;
    EXPECT_NEAR(mid.x, 0.0f, 1.0e-4f);
    EXPECT_NEAR(mid.y, 0.0f, 1.0e-4f);
    EXPECT_NEAR(mid.z, std::sin(expected), 1.0e-4f);
    EXPECT_NEAR(mid.w, std::cos(expected), 1.0e-4f);
    EXPECT_NEAR(std::sqrt(mid.z * mid.z + mid.w * mid.w), 1.0f, 1.0e-4f);
}

TEST(GltfAsset, RejectsMalformedInput) {
    GltfAsset asset;
    std::string error;
    const char* badJson = "{ not valid gltf";
    EXPECT_FALSE(asset.loadFromMemory(badJson, std::strlen(badJson), nullptr, &error));
    EXPECT_FALSE(asset.isValid());
    EXPECT_FALSE(error.empty());

    error.clear();
    EXPECT_FALSE(asset.loadFromMemory(nullptr, 0, nullptr, &error));
    EXPECT_FALSE(error.empty());
}
