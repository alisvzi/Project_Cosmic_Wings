#include "app/DemoScene.h"

#include "app/AssetPaths.h"
#include "app/ProceduralTextures.h"
#include "core/Log.h"
#include "renderer/Camera2D.h"
#include "renderer/Renderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <sstream>
#include <string_view>
#include <utility>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>

namespace cw::app {
namespace {

constexpr const char* kLogCategory = "scene";

struct ShipPose {
    glm::vec2 position;
    float rotation;
    float size;
    std::uint32_t tint;
};

std::string base64Encode(const std::uint8_t* data, std::size_t size) {
    static constexpr char kTable[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((size + 2) / 3) * 4);
    for (std::size_t i = 0; i < size; i += 3) {
        const std::uint32_t b0 = data[i];
        const std::uint32_t b1 = (i + 1 < size) ? data[i + 1] : 0;
        const std::uint32_t b2 = (i + 2 < size) ? data[i + 2] : 0;
        const std::uint32_t triple = (b0 << 16) | (b1 << 8) | b2;
        out += kTable[(triple >> 18) & 0x3F];
        out += kTable[(triple >> 12) & 0x3F];
        out += (i + 1 < size) ? kTable[(triple >> 6) & 0x3F] : '=';
        out += (i + 2 < size) ? kTable[triple & 0x3F] : '=';
    }
    return out;
}

void appendBytes(std::vector<std::uint8_t>& out, const void* data, std::size_t size) {
    const auto* bytes = static_cast<const std::uint8_t*>(data);
    out.insert(out.end(), bytes, bytes + size);
}

void replaceToken(std::string& text, const std::string& token, const std::string& value) {
    const std::size_t pos = text.find(token);
    if (pos != std::string::npos) {
        text.replace(pos, token.size(), value);
    }
}

/// Builds the original low-poly showcase ship as a self-contained glTF JSON
/// document (embedded base64 buffer) — used when assets/models/demo_ship.gltf
/// is not present next to the executable.
std::string makeEmbeddedDemoGltfJson() {
    struct V3 {
        float x;
        float y;
        float z;
    };
    struct Face {
        V3 corners[3];
        float r;
        float g;
        float b;
    };
    const V3 N{0.00f, 1.25f, 0.05f};
    const V3 R1{0.00f, 0.45f, 0.38f};
    const V3 R2{0.00f, -0.55f, 0.34f};
    const V3 LM{-0.38f, -0.10f, 0.16f};
    const V3 RM{0.38f, -0.10f, 0.16f};
    const V3 LT{-1.15f, -0.55f, 0.02f};
    const V3 RT{1.15f, -0.55f, 0.02f};
    const V3 LB{-0.45f, -0.80f, 0.04f};
    const V3 RB{0.45f, -0.80f, 0.04f};
    const V3 TB{0.00f, -0.90f, 0.22f};

    const Face faces[] = {
        {{N, LM, R1}, 0.92f, 0.98f, 1.00f},
        {{N, R1, RM}, 0.92f, 0.98f, 1.00f},
        {{LM, R2, R1}, 0.78f, 0.88f, 1.00f},
        {{R1, R2, RM}, 0.78f, 0.88f, 1.00f},
        {{LM, LT, LB}, 0.55f, 0.68f, 0.95f},
        {{LM, LB, R2}, 0.62f, 0.75f, 0.98f},
        {{RM, RB, RT}, 0.55f, 0.68f, 0.95f},
        {{R2, RB, RM}, 0.62f, 0.75f, 0.98f},
        {{LB, TB, RB}, 0.70f, 0.80f, 1.00f},
        {{R2, LB, TB}, 0.70f, 0.80f, 1.00f},
        {{R2, TB, RB}, 0.70f, 0.80f, 1.00f},
        {{LB, RB, TB}, 0.30f, 0.36f, 0.52f},
    };

    std::vector<float> positions;
    std::vector<float> normals;
    std::vector<float> colors;
    std::vector<std::uint16_t> indices;
    float minX = 1e9f, minY = 1e9f, minZ = 1e9f;
    float maxX = -1e9f, maxY = -1e9f, maxZ = -1e9f;

    for (const Face& face : faces) {
        const V3& a = face.corners[0];
        const V3& b = face.corners[1];
        const V3& c = face.corners[2];
        const glm::vec3 ab(b.x - a.x, b.y - a.y, b.z - a.z);
        const glm::vec3 ac(c.x - a.x, c.y - a.y, c.z - a.z);
        glm::vec3 n = glm::cross(ab, ac);
        const float length = glm::length(n);
        n = length > 1e-8f ? n / length : glm::vec3(0.0f, 0.0f, 1.0f);

        const auto base = static_cast<std::uint16_t>(positions.size() / 3);
        for (const V3& v : face.corners) {
            positions.insert(positions.end(), {v.x, v.y, v.z});
            normals.insert(normals.end(), {n.x, n.y, n.z});
            colors.insert(colors.end(), {face.r, face.g, face.b, 1.0f});
            minX = std::min(minX, v.x);
            minY = std::min(minY, v.y);
            minZ = std::min(minZ, v.z);
            maxX = std::max(maxX, v.x);
            maxY = std::max(maxY, v.y);
            maxZ = std::max(maxZ, v.z);
        }
        indices.insert(indices.end(), {base, static_cast<std::uint16_t>(base + 1),
                                       static_cast<std::uint16_t>(base + 2)});
    }

    const float times[3] = {0.0f, 0.5f, 1.0f};
    const float translations[9] = {0.0f, 0.0f, 0.0f, 0.0f, 0.16f, 0.0f, 0.0f, 0.0f, 0.0f};

    std::vector<std::uint8_t> blob;
    const auto addChunk = [&blob](const void* data, std::size_t size) {
        while (blob.size() % 4 != 0) {
            blob.push_back(0);
        }
        const std::size_t offset = blob.size();
        appendBytes(blob, data, size);
        return std::pair<std::size_t, std::size_t>{offset, size};
    };
    const auto posChunk = addChunk(positions.data(), positions.size() * sizeof(float));
    const auto nrmChunk = addChunk(normals.data(), normals.size() * sizeof(float));
    const auto colChunk = addChunk(colors.data(), colors.size() * sizeof(float));
    const auto idxChunk = addChunk(indices.data(), indices.size() * sizeof(std::uint16_t));
    const auto timeChunk = addChunk(times, sizeof(times));
    const auto trChunk = addChunk(translations, sizeof(translations));
    while (blob.size() % 4 != 0) {
        blob.push_back(0);
    }

    const std::string vertexCount = std::to_string(positions.size() / 3);
    const std::string indexCount = std::to_string(indices.size());
    const auto num = [](float v) {
        std::ostringstream stream;
        stream << v;
        return stream.str();
    };

    std::string json = R"({
  "asset": {"version": "2.0", "generator": "Cosmic Wings DemoScene"},
  "scene": 0,
  "scenes": [{"name": "DemoScene", "nodes": [0]}],
  "nodes": [{"name": "demo_ship", "mesh": 0}],
  "meshes": [{"name": "demo_ship", "primitives": [{"attributes": {"POSITION": 0, "NORMAL": 1, "COLOR_0": 2}, "indices": 3, "material": 0}]}],
  "materials": [{"name": "hull", "pbrMetallicRoughness": {"baseColorFactor": [0.95, 0.97, 1.0, 1.0], "metallicFactor": 0.6, "roughnessFactor": 0.45}}],
  "animations": [{"name": "hover", "channels": [{"sampler": 0, "target": {"node": 0, "path": "translation"}}], "samplers": [{"input": 4, "output": 5, "interpolation": "LINEAR"}]}],
  "accessors": [
    {"bufferView": 0, "componentType": 5126, "count": __VCOUNT__, "type": "VEC3", "min": [__MINX__, __MINY__, __MINZ__], "max": [__MAXX__, __MAXY__, __MAXZ__]},
    {"bufferView": 1, "componentType": 5126, "count": __VCOUNT__, "type": "VEC3"},
    {"bufferView": 2, "componentType": 5126, "count": __VCOUNT__, "type": "VEC4"},
    {"bufferView": 3, "componentType": 5123, "count": __ICOUNT__, "type": "SCALAR"},
    {"bufferView": 4, "componentType": 5126, "count": 3, "type": "SCALAR", "min": [0.0], "max": [1.0]},
    {"bufferView": 5, "componentType": 5126, "count": 3, "type": "VEC3"}
  ],
  "bufferViews": [
    {"buffer": 0, "byteOffset": __POSOFF__, "byteLength": __POSLEN__, "target": 34962},
    {"buffer": 0, "byteOffset": __NRMOFF__, "byteLength": __NRMLEN__, "target": 34962},
    {"buffer": 0, "byteOffset": __COLOFF__, "byteLength": __COLLEN__, "target": 34962},
    {"buffer": 0, "byteOffset": __IDXOFF__, "byteLength": __IDXLEN__, "target": 34963},
    {"buffer": 0, "byteOffset": __TIMEOFF__, "byteLength": __TIMELEN__},
    {"buffer": 0, "byteOffset": __TROFF__, "byteLength": __TRLEN__}
  ],
  "buffers": [{"byteLength": __BUFLEN__, "uri": "data:application/octet-stream;base64,__BASE64__"}]
})";

    replaceToken(json, "__VCOUNT__", vertexCount);
    replaceToken(json, "__ICOUNT__", indexCount);
    replaceToken(json, "__MINX__", num(minX));
    replaceToken(json, "__MINY__", num(minY));
    replaceToken(json, "__MINZ__", num(minZ));
    replaceToken(json, "__MAXX__", num(maxX));
    replaceToken(json, "__MAXY__", num(maxY));
    replaceToken(json, "__MAXZ__", num(maxZ));
    replaceToken(json, "__POSOFF__", std::to_string(posChunk.first));
    replaceToken(json, "__POSLEN__", std::to_string(posChunk.second));
    replaceToken(json, "__NRMOFF__", std::to_string(nrmChunk.first));
    replaceToken(json, "__NRMLEN__", std::to_string(nrmChunk.second));
    replaceToken(json, "__COLOFF__", std::to_string(colChunk.first));
    replaceToken(json, "__COLLEN__", std::to_string(colChunk.second));
    replaceToken(json, "__IDXOFF__", std::to_string(idxChunk.first));
    replaceToken(json, "__IDXLEN__", std::to_string(idxChunk.second));
    replaceToken(json, "__TIMEOFF__", std::to_string(timeChunk.first));
    replaceToken(json, "__TIMELEN__", std::to_string(timeChunk.second));
    replaceToken(json, "__TROFF__", std::to_string(trChunk.first));
    replaceToken(json, "__TRLEN__", std::to_string(trChunk.second));
    replaceToken(json, "__BUFLEN__", std::to_string(blob.size()));
    replaceToken(json, "__BASE64__", base64Encode(blob.data(), blob.size()));
    return json;
}

ShipPose playerPose(int index, float time) {
    if (index == 0) {
        return {{-6.2f, -1.4f + 0.35f * std::sin(time * 1.6f)},
                0.06f * std::sin(time * 0.9f), 4.6f,
                renderer::packRgba(120, 215, 255, 255)};
    }
    return {{6.0f, 1.2f + 0.32f * std::sin(time * 1.35f + 1.7f)},
            0.06f * std::sin(time * 0.8f + 2.1f), 4.1f,
            renderer::packRgba(255, 190, 105, 255)};
}

}  // namespace

DemoScene::~DemoScene() {
    shutdown();
}

bool DemoScene::initialize(const renderer::ShaderHandles& shaders,
                           localization::Localization* localization, std::string* errorOut) {
    if (ready_) {
        return true;
    }
    shutdown();
    localization_ = localization;

    if (!background_.initialize(errorOut)) {
        return false;
    }
    if (!batch_.initialize(4096, errorOut)) {
        background_.shutdown();
        return false;
    }
    if (!particles_.initialize(2048, 0xC05A1C5u, errorOut)) {
        batch_.shutdown();
        background_.shutdown();
        return false;
    }
    if (!createProceduralTextures(errorOut)) {
        shutdown();
        return false;
    }

    // Localized sample block is optional: without fonts/shaping the showcase
    // still renders its 3D/sprites/particles.
    const std::vector<std::filesystem::path> fonts = defaultFontFiles();
    if (!fonts.empty()) {
        std::string textError;
        if (!menuText_.initialize(fonts, 30.0f, &textError)) {
            core::Log::warn(kLogCategory, "demo text renderer unavailable: " + textError);
        }
    }

    // The glTF model is optional; the scene still renders if it is missing.
    std::string modelError;
    if (!loadDemoModel(&modelError)) {
        core::Log::warn(kLogCategory, "demo glTF model not loaded: " + modelError);
    }
    (void)shaders;

    ready_ = true;
    return true;
}

bool DemoScene::createProceduralTextures(std::string* errorOut) {
    constexpr int kShipSize = 96;
    const std::vector<std::uint8_t> ship = makeShipTexture(kShipSize, kShipSize);
    if (!shipTexture_.createRGBA8(kShipSize, kShipSize, ship.data(), errorOut)) {
        return false;
    }

    constexpr int kGlowSize = 64;
    const std::vector<std::uint8_t> glow = makeGlowTexture(kGlowSize);
    if (!glowTexture_.createRGBA8(kGlowSize, kGlowSize, glow.data(), errorOut)) {
        return false;
    }

    const std::uint8_t whitePixel[4] = {255, 255, 255, 255};
    if (!whiteTexture_.createRGBA8(1, 1, whitePixel, errorOut)) {
        return false;
    }
    return true;
}

bool DemoScene::loadDemoModel(std::string* errorOut) {
    static const char* kCandidates[] = {
        "assets/models/demo_ship.gltf",
        "../assets/models/demo_ship.gltf",
        "../../assets/models/demo_ship.gltf",
    };
    std::string lastError;
    for (const char* candidate : kCandidates) {
        if (!std::filesystem::exists(candidate)) {
            continue;
        }
        if (!demoModel_.loadFromFile(candidate, &lastError)) {
            continue;
        }
        if (!modelRenderer_.initialize(demoModel_, &lastError)) {
            demoModel_.clear();
            continue;
        }
        modelReady_ = true;
        core::Log::info(kLogCategory,
                        "loaded demo glTF: " + std::string(candidate) + " (" +
                            std::to_string(demoModel_.meshes().size()) + " meshes, " +
                            std::to_string(demoModel_.animations().size()) + " animations)");
        return true;
    }

    // No asset file next to the executable: fall back to the same model built
    // into memory so the showcase still renders an animated glTF mesh.
    const std::string embedded = makeEmbeddedDemoGltfJson();
    if (demoModel_.loadFromMemory(embedded.data(), embedded.size(), nullptr, &lastError) &&
        modelRenderer_.initialize(demoModel_, &lastError)) {
        modelReady_ = true;
        core::Log::info(kLogCategory,
                        "loaded embedded demo glTF (" +
                            std::to_string(demoModel_.meshes().size()) + " meshes, " +
                            std::to_string(demoModel_.animations().size()) + " animations)");
        return true;
    }
    demoModel_.clear();
    if (errorOut != nullptr) {
        *errorOut = lastError.empty() ? "demo glTF model unavailable" : lastError;
    }
    return false;
}

void DemoScene::shutdown() noexcept {
    menuText_.shutdown();
    localization_ = nullptr;
    modelRenderer_.shutdown();
    demoModel_.clear();
    modelReady_ = false;
    whiteTexture_.destroy();
    glowTexture_.destroy();
    shipTexture_.destroy();
    particles_.shutdown();
    batch_.shutdown();
    background_.shutdown();
    emitAccumulator_ = 0.0f;
    seeded_ = false;
    ready_ = false;
}

void DemoScene::emitEngineTrails(float dt, float timeSeconds) {
    if (!seeded_) {
        // Seed the screen with some exhaust so the scene looks alive instantly.
        for (int i = 0; i < 2; ++i) {
            const ShipPose pose = playerPose(i, timeSeconds);
            renderer::ParticleSpawnParams params;
            params.position = pose.position + glm::vec2(0.0f, -pose.size * 0.42f);
            params.depth = 0.01f;
            params.lifetimeMin = 0.35f;
            params.lifetimeMax = 0.85f;
            params.speedMin = 1.5f;
            params.speedMax = 4.5f;
            params.directionRad = -1.5707963f;
            params.spreadRad = 0.75f;
            params.sizeStart = 1.1f;
            params.sizeEnd = 0.15f;
            params.colorStart = i == 0 ? glm::vec4(0.35f, 0.8f, 1.0f, 0.65f)
                                       : glm::vec4(1.0f, 0.65f, 0.3f, 0.65f);
            params.colorEnd = glm::vec4(0.2f, 0.3f, 0.8f, 0.0f);
            particles_.emit(params, 24);
        }
        seeded_ = true;
    }

    emitAccumulator_ += dt * 90.0f;
    int budget = static_cast<int>(emitAccumulator_);
    if (budget <= 0) {
        return;
    }
    emitAccumulator_ -= static_cast<float>(budget);
    budget = std::min(budget, 8);

    for (int i = 0; i < 2; ++i) {
        const ShipPose pose = playerPose(i, timeSeconds);
        renderer::ParticleSpawnParams params;
        params.position = pose.position + glm::vec2(0.0f, -pose.size * 0.42f);
        params.depth = 0.01f;
        params.lifetimeMin = 0.3f;
        params.lifetimeMax = 0.8f;
        params.speedMin = 1.5f;
        params.speedMax = 4.5f;
        params.directionRad = -1.5707963f;
        params.spreadRad = 0.7f;
        params.sizeStart = 1.0f;
        params.sizeEnd = 0.1f;
        params.colorStart = i == 0 ? glm::vec4(0.35f, 0.8f, 1.0f, 0.6f)
                                   : glm::vec4(1.0f, 0.65f, 0.3f, 0.6f);
        params.colorEnd = glm::vec4(0.2f, 0.3f, 0.8f, 0.0f);
        particles_.emit(params, static_cast<std::uint32_t>(budget));
    }
}

void DemoScene::update(float dt, float timeSeconds) {
    if (!ready_) {
        return;
    }
    emitEngineTrails(dt, timeSeconds);
    particles_.update(dt);
}

void DemoScene::render(const renderer::ShaderHandles& shaders, const renderer::Camera2D& camera,
                       float timeSeconds) {
    if (!ready_) {
        return;
    }

    background_.render(renderer::Renderer::kBackgroundView, shaders, timeSeconds, camera.aspect(),
                       1.0f, 1.0f);

    // 3D-style glTF showcase model (opaque, depth-tested) first in the world view.
    if (modelReady_) {
        demoModel_.evaluateAnimation(demoModel_.animations().empty() ? -1 : 0, timeSeconds);
        const glm::mat4 root =
            glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 2.1f, 0.0f)) *
            glm::rotate(glm::mat4(1.0f), 0.55f * std::sin(timeSeconds * 0.6f),
                        glm::vec3(0.0f, 1.0f, 0.0f)) *
            glm::scale(glm::mat4(1.0f), glm::vec3(2.1f, 2.1f, 2.1f));
        modelRenderer_.render(renderer::Renderer::kWorldView, shaders, demoModel_, whiteTexture_,
                              root);
    }

    // 2.5D player ship sprites.
    batch_.begin(renderer::Renderer::kWorldView, shaders, shipTexture_,
                 renderer::BlendMode::Alpha);
    for (int i = 0; i < 2; ++i) {
        const ShipPose pose = playerPose(i, timeSeconds);
        renderer::SpriteDraw sprite;
        sprite.position = pose.position;
        sprite.size = glm::vec2(pose.size, pose.size);
        sprite.rotation = pose.rotation;
        sprite.color = pose.tint;
        sprite.depth = 0.0f;
        batch_.draw(sprite);
    }
    batch_.end();

    // Additive engine trails and glow particles.
    particles_.render(batch_, renderer::Renderer::kWorldView, shaders, glowTexture_,
                      renderer::BlendMode::Additive);

    drawLocalizationSample(shaders, camera);
}

void DemoScene::drawLocalizationSample(const renderer::ShaderHandles& shaders,
                                       const renderer::Camera2D& camera) {
    if (localization_ == nullptr || !menuText_.isReady()) {
        return;
    }
    localization::Localization& loc = *localization_;
    const localization::Direction direction = loc.direction();
    const bool rtl = direction == localization::Direction::Rtl;
    const float pixelsPerWorldUnit = 1.0f / camera.worldPerPixel().x;
    // Rasterize the menu glyphs at the scene target's density (TD-026) before
    // reading the shaper metrics used for the line step.
    menuText_.setPixelsPerWorldUnit(pixelsPerWorldUnit);
    const float lineStep = menuText_.shaper().lineHeight() / pixelsPerWorldUnit;
    // The menu block is anchored at the logical start edge: physical left for
    // LTR, physical right for RTL. Start alignment extends the text inward
    // from that anchor, so RTL lines grow leftward and stay on-screen.
    const float startX = rtl ? 15.0f : -15.0f;
    const renderer::TextAlign align = renderer::TextAlign::Start;

    const std::uint32_t heading = renderer::packRgba(255, 225, 160, 255);
    const std::uint32_t body = renderer::packRgba(225, 240, 255, 235);
    const std::uint32_t dim = renderer::packRgba(160, 195, 230, 220);
    constexpr float kDepth = 0.2f;

    float y = 7.9f;
    const auto drawKey = [&](std::string_view key, std::uint32_t color) {
        const localization::ShapedText shaped = menuText_.layout(loc.translate(key), direction);
        menuText_.draw(batch_, shaders, renderer::Renderer::kWorldView, shaped, {startX, y}, align,
                       color, kDepth, pixelsPerWorldUnit);
        y -= lineStep * 1.15f;
    };

    drawKey("MENU_PLAY", heading);
    drawKey("MENU_SUBTITLE", dim);
    y -= lineStep * 0.5f;
    drawKey("MENU_SINGLE_PLAYER", body);
    drawKey("MENU_TWO_PLAYER", body);
    drawKey("MENU_SETTINGS", body);
    drawKey("MENU_EXIT", body);

    const localization::ShapedText sample =
        menuText_.layout(loc.translate("HUD_SAMPLE_MIXED"), direction);
    menuText_.draw(batch_, shaders, renderer::Renderer::kWorldView, sample, {startX, -7.7f},
                   align, dim, kDepth, pixelsPerWorldUnit);
}

}  // namespace cw::app
