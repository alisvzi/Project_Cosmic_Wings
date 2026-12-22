#include "gameplay/Sentinel.h"

namespace cw::gameplay {

const char* sentinelStateName(SentinelState state) noexcept {
    switch (state) {
        case SentinelState::Entering:
            return "entering";
        case SentinelState::Anchored:
            return "anchored";
        case SentinelState::Patrolling:
            return "patrolling";
        case SentinelState::Aiming:
            return "aiming";
        case SentinelState::Bursting:
            return "bursting";
        case SentinelState::Venting:
            return "venting";
        case SentinelState::Withdrawing:
            return "withdrawing";
    }
    return "unknown";
}

float sentinelChapterHealthMultiplier(int chapter) noexcept {
    // §4.3: chapters 4, 6, 7, 8, 9, 10 -> 1.35, 1.59, 1.73, 1.88, 2.04, 2.22.
    switch (chapter) {
        case 4:
            return 1.35f;
        case 6:
            return 1.59f;
        case 7:
            return 1.73f;
        case 8:
            return 1.88f;
        case 9:
            return 2.04f;
        case 10:
            return 2.22f;
        default:
            return 1.0f;
    }
}

int sentinelChapterLimit(int chapter) noexcept {
    // §4.8: 1–3 none, chapter 4 one, chapter 5 prohibited, 6 one, 7–9 two,
    // chapter 10 three.
    switch (chapter) {
        case 4:
        case 6:
            return 1;
        case 7:
        case 8:
        case 9:
            return 2;
        case 10:
            return 3;
        default:
            return 0;
    }
}

}  // namespace cw::gameplay
