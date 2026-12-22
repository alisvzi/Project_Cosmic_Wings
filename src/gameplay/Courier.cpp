#include "gameplay/Courier.h"

namespace cw::gameplay {

std::vector<CourierChapterStats> defaultCourierChapters() {
    constexpr EnemyArchetype kDrone = EnemyArchetype::Drone;
    constexpr EnemyArchetype kWeaver = EnemyArchetype::Weaver;
    constexpr EnemyArchetype kLancer = EnemyArchetype::Lancer;
    return {
        {1, 160, 750, 0.90f, 3.2f, {}},
        {2, 180, 850, 0.94f, 3.1f, {}},
        {3, 210, 1000, 0.98f, 3.0f, {kDrone}},
        {4, 245, 1200, 1.00f, 2.8f, {kDrone, kDrone}},
        {6, 310, 1500, 1.04f, 2.7f, {kWeaver}},
        {7, 355, 1750, 1.08f, 2.6f, {kDrone, kDrone}},
        {8, 410, 2000, 1.12f, 2.5f, {kWeaver, kDrone}},
        {9, 470, 2300, 1.16f, 2.4f, {kWeaver, kWeaver}},
        {10, 540, 2700, 1.20f, 2.3f, {kLancer}},
    };
}

const CourierChapterStats* CourierConfig::statsForChapter(int chapter) const noexcept {
    for (const CourierChapterStats& entry : chapters) {
        if (entry.chapter == chapter) {
            return &entry;
        }
    }
    return nullptr;
}

const char* encounterKindName(EncounterKind kind) noexcept {
    switch (kind) {
        case EncounterKind::Courier:
            return "courier";
        case EncounterKind::SupplyRun:
            return "supply_run";
        case EncounterKind::None:
        default:
            return "none";
    }
}

const char* courierStateName(CourierState state) noexcept {
    switch (state) {
        case CourierState::Entering:
            return "entering";
        case CourierState::Traverse:
            return "traverse";
        case CourierState::Return:
            return "return";
        case CourierState::Evade:
            return "evade";
        case CourierState::EscapeWarning:
            return "escape_warning";
        case CourierState::Escaping:
            return "escaping";
        case CourierState::Resolved:
        default:
            return "resolved";
    }
}

bool parsePickupTypeName(std::string_view text, PickupType* out) noexcept {
    if (text == "star_core") {
        if (out != nullptr) *out = PickupType::StarCore;
        return true;
    }
    if (text == "weapon_beacon") {
        if (out != nullptr) *out = PickupType::WeaponBeacon;
        return true;
    }
    return false;
}

}  // namespace cw::gameplay
