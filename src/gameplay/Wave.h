#pragma once

#include "gameplay/Enemy.h"

#include <string>
#include <string_view>
#include <vector>

#include <glm/glm.hpp>

namespace cw::gameplay {

/// Shapes used when a formation spawns: a straight line, a V with the leader
/// at the apex, or a gentle arc.
enum class FormationShape {
    Line,
    V,
    Arc,
};

/// One formation spawn event inside a wave script. `time` is measured in
/// seconds from the start of the wave.
struct FormationSpec {
    float time = 0.0f;
    EnemyArchetype archetype = EnemyArchetype::Drone;
    FormationShape shape = FormationShape::Line;
    int count = 3;
    glm::vec2 origin{0.0f, 10.5f};
    float spacing = 1.8f;
    float swayAmplitude = 0.5f;
    float swayFrequency = 0.8f;
};

/// Wave script and inter-wave rules (Phase 5). The single defined wave loops
/// with scaled enemy health (`healthScalePerWave` per completed wave).
struct WaveConfig {
    std::vector<FormationSpec> formations;
    float clearDelay = 2.5f;
    int clearBonus = 250;
    float healthScalePerWave = 0.15f;
};

/// Local offsets relative to the formation anchor for one formation shape.
/// Offsets are in the same order as slots; the formation anchor itself moves
/// down the playfield.
std::vector<glm::vec2> formationOffsets(FormationShape shape, int count, float spacing);

const char* archetypeName(EnemyArchetype archetype) noexcept;
const char* formationShapeName(FormationShape shape) noexcept;

bool parseArchetype(std::string_view text, EnemyArchetype* out) noexcept;
bool parseFormationShape(std::string_view text, FormationShape* out) noexcept;

/// Default tuning for one archetype (matches assets/data/gameplay.json).
EnemyTuning defaultEnemyTuning(EnemyArchetype archetype) noexcept;

/// Default single-wave script: a V of Drones, a line of Weavers and an arc of
/// Lancers. Used when no data file is present and mirrored in
/// assets/data/gameplay.json.
WaveConfig defaultWaveConfig();

}  // namespace cw::gameplay
