#include "gameplay/Wave.h"

#include <cmath>

namespace cw::gameplay {

std::vector<glm::vec2> formationOffsets(FormationShape shape, int count, float spacing) {
    count = count < 1 ? 1 : count;
    std::vector<glm::vec2> offsets;
    offsets.reserve(static_cast<std::size_t>(count));
    const float step = spacing <= 0.0f ? 0.0f : spacing;

    switch (shape) {
        case FormationShape::Line: {
            const float mid = static_cast<float>(count - 1) * 0.5f;
            for (int i = 0; i < count; ++i) {
                offsets.push_back({(static_cast<float>(i) - mid) * step, 0.0f});
            }
            break;
        }
        case FormationShape::V: {
            // Slot 0 is the leader at the apex; following slots alternate
            // left/right and step back (upward) along the V wings.
            for (int i = 0; i < count; ++i) {
                if (i == 0) {
                    offsets.push_back({0.0f, 0.0f});
                    continue;
                }
                const int pair = (i + 1) / 2;
                const float side = (i % 2 == 1) ? -1.0f : 1.0f;
                offsets.push_back({side * static_cast<float>(pair) * step,
                                   static_cast<float>(pair) * step * 0.72f});
            }
            break;
        }
        case FormationShape::Arc: {
            const float mid = static_cast<float>(count - 1) * 0.5f;
            for (int i = 0; i < count; ++i) {
                const float x = (static_cast<float>(i) - mid) * step;
                offsets.push_back({x, -0.14f * x * x});
            }
            break;
        }
    }
    return offsets;
}

const char* archetypeName(EnemyArchetype archetype) noexcept {
    switch (archetype) {
        case EnemyArchetype::Drone:
            return "drone";
        case EnemyArchetype::Weaver:
            return "weaver";
        case EnemyArchetype::Lancer:
            return "lancer";
        case EnemyArchetype::Sentinel:
            return "sentinel";
    }
    return "drone";
}

const char* formationShapeName(FormationShape shape) noexcept {
    switch (shape) {
        case FormationShape::Line:
            return "line";
        case FormationShape::V:
            return "v";
        case FormationShape::Arc:
            return "arc";
    }
    return "line";
}

bool parseArchetype(std::string_view text, EnemyArchetype* out) noexcept {
    if (text == "drone") {
        if (out != nullptr) *out = EnemyArchetype::Drone;
        return true;
    }
    if (text == "weaver") {
        if (out != nullptr) *out = EnemyArchetype::Weaver;
        return true;
    }
    if (text == "lancer") {
        if (out != nullptr) *out = EnemyArchetype::Lancer;
        return true;
    }
    if (text == "sentinel") {
        if (out != nullptr) *out = EnemyArchetype::Sentinel;
        return true;
    }
    return false;
}

bool parseFormationShape(std::string_view text, FormationShape* out) noexcept {
    if (text == "line") {
        if (out != nullptr) *out = FormationShape::Line;
        return true;
    }
    if (text == "v") {
        if (out != nullptr) *out = FormationShape::V;
        return true;
    }
    if (text == "arc") {
        if (out != nullptr) *out = FormationShape::Arc;
        return true;
    }
    return false;
}

EnemyTuning defaultEnemyTuning(EnemyArchetype archetype) noexcept {
    EnemyTuning tuning;
    switch (archetype) {
        case EnemyArchetype::Drone:
            tuning.health = 20;
            tuning.speed = 2.1f;
            tuning.radius = 0.55f;
            tuning.score = 100;
            tuning.fireInterval = 2.4f;
            tuning.projectileSpeed = 8.0f;
            tuning.projectileDamage = 10;
            tuning.swayAmplitude = 0.5f;
            tuning.swayFrequency = 1.4f;
            break;
        case EnemyArchetype::Weaver:
            tuning.health = 30;
            tuning.speed = 2.6f;
            tuning.radius = 0.55f;
            tuning.score = 150;
            tuning.fireInterval = 1.9f;
            tuning.projectileSpeed = 9.5f;
            tuning.projectileDamage = 12;
            tuning.swayAmplitude = 2.2f;
            tuning.swayFrequency = 2.0f;
            break;
        case EnemyArchetype::Lancer:
            tuning.health = 90;
            tuning.speed = 1.2f;
            tuning.radius = 0.8f;
            tuning.score = 300;
            tuning.fireInterval = 2.8f;
            tuning.projectileSpeed = 9.0f;
            tuning.projectileDamage = 15;
            tuning.swayAmplitude = 0.0f;
            tuning.swayFrequency = 0.0f;
            break;
        case EnemyArchetype::Sentinel:
            // Base chapter-4 stats from §4.3, converted at 40 px = 1 world unit.
            tuning.health = 125;
            tuning.speed = 2.875f;
            tuning.radius = 0.625f;
            tuning.score = 450;
            tuning.fireInterval = 3.2f;
            tuning.projectileSpeed = 6.125f;
            tuning.projectileDamage = 10;
            tuning.swayAmplitude = 0.0f;
            tuning.swayFrequency = 0.0f;
            break;
    }
    return tuning;
}

WaveConfig defaultWaveConfig() {
    WaveConfig wave;
    wave.clearDelay = 2.5f;
    wave.clearBonus = 250;
    wave.healthScalePerWave = 0.15f;

    FormationSpec drones;
    drones.time = 0.8f;
    drones.archetype = EnemyArchetype::Drone;
    drones.shape = FormationShape::V;
    drones.count = 5;
    drones.origin = {0.0f, 10.5f};
    drones.spacing = 1.7f;
    drones.swayAmplitude = 0.6f;
    drones.swayFrequency = 0.8f;
    wave.formations.push_back(drones);

    FormationSpec weavers;
    weavers.time = 4.5f;
    weavers.archetype = EnemyArchetype::Weaver;
    weavers.shape = FormationShape::Line;
    weavers.count = 4;
    weavers.origin = {-6.0f, 10.5f};
    weavers.spacing = 2.4f;
    weavers.swayAmplitude = 2.2f;
    weavers.swayFrequency = 1.6f;
    wave.formations.push_back(weavers);

    FormationSpec lancers;
    lancers.time = 8.5f;
    lancers.archetype = EnemyArchetype::Lancer;
    lancers.shape = FormationShape::Arc;
    lancers.count = 3;
    lancers.origin = {5.5f, 10.5f};
    lancers.spacing = 2.6f;
    lancers.swayAmplitude = 0.3f;
    lancers.swayFrequency = 0.6f;
    wave.formations.push_back(lancers);

    return wave;
}

}  // namespace cw::gameplay
