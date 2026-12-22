#pragma once

namespace cw::gameplay {

/// Campaign structure shared by the hazard, courier and supply-run layers
/// (Phase 6d-1 / 6d-2). The endless wave loop maps its wave counter onto the
/// ten-chapter campaign: ten numbered waves per chapter, chapter 5 is the
/// hazard-only Shatterveil chapter and local wave 9 of every chapter carries
/// the bonus encounter (courier or Supply Run).
constexpr int kCampaignChapters = 10;
constexpr int kWavesPerChapter = 10;
constexpr int kCourierLocalWave = 9;
constexpr int kHazardOnlyChapter = 5;

/// Chapter (1..10) for a wave number; waves past chapter 10 stay on chapter 10.
constexpr int campaignChapterForWave(int wave) noexcept {
    const int w = wave < 1 ? 1 : wave;
    const int chapter = (w - 1) / kWavesPerChapter + 1;
    return chapter > kCampaignChapters ? kCampaignChapters : chapter;
}

/// Local wave number (1..10) inside the chapter of `wave`.
constexpr int campaignLocalWave(int wave) noexcept {
    const int w = wave < 1 ? 1 : wave;
    return (w - 1) % kWavesPerChapter + 1;
}

}  // namespace cw::gameplay
