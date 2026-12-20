#include <gtest/gtest.h>

#include "localization/Catalog.h"
#include "localization/Locale.h"
#include "localization/Localization.h"
#include "localization/TextShaper.h"

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

using namespace cw::localization;

namespace {

std::filesystem::path findRepoPath(const std::filesystem::path& relative) {
    for (const char* prefix : {"", "../", "../../"}) {
        const std::filesystem::path candidate = std::filesystem::path(prefix) / relative;
        std::error_code error;
        if (std::filesystem::exists(candidate, error)) {
            return candidate;
        }
    }
    return {};
}

std::vector<std::filesystem::path> testFonts() {
    std::vector<std::filesystem::path> fonts;
    const std::filesystem::path latin = findRepoPath("assets/fonts/Oxanium.ttf");
    const std::filesystem::path persian = findRepoPath("assets/fonts/Vazirmatn-Regular.ttf");
    if (!latin.empty()) {
        fonts.push_back(latin);
    }
    if (!persian.empty()) {
        fonts.push_back(persian);
    }
    return fonts;
}

bool containsIssue(const std::vector<std::string>& issues, const std::string& needle) {
    return std::any_of(issues.begin(), issues.end(), [&needle](const std::string& issue) {
        return issue.find(needle) != std::string::npos;
    });
}

constexpr const char* kEnglishJson = R"({
  "MENU_PLAY": "Play",
  "MENU_TWO_PLAYER": "Two-Player Co-op",
  "HUD_SCORE": "Score",
  "HUD_WAVE": "Wave {number}",
  "GAME_OVER": "Game Over"
})";

constexpr const char* kPersianJson = R"({
  "MENU_PLAY": "شروع بازی",
  "MENU_TWO_PLAYER": "بازی دونفره",
  "HUD_SCORE": "امتیاز",
  "HUD_WAVE": "موج {number}",
  "GAME_OVER": "پایان بازی"
})";

}  // namespace

// --- Locale -----------------------------------------------------------------

TEST(Locale, CodesDirectionsAndParsing) {
    EXPECT_EQ(localeCode(Locale::En), "en");
    EXPECT_EQ(localeCode(Locale::Fa), "fa");
    EXPECT_EQ(localeDirection(Locale::En), Direction::Ltr);
    EXPECT_EQ(localeDirection(Locale::Fa), Direction::Rtl);
    EXPECT_EQ(directionName(Direction::Ltr), "ltr");
    EXPECT_EQ(directionName(Direction::Rtl), "rtl");

    ASSERT_TRUE(localeFromCode("en").has_value());
    EXPECT_EQ(*localeFromCode("en"), Locale::En);
    ASSERT_TRUE(localeFromCode("FA").has_value());
    EXPECT_EQ(*localeFromCode("FA"), Locale::Fa);
    EXPECT_FALSE(localeFromCode("de").has_value());
    EXPECT_FALSE(localeFromCode("").has_value());
    EXPECT_FALSE(localeFromCode("eng").has_value());
}

// --- Catalog ----------------------------------------------------------------

TEST(Catalog, ValidatesStableKeyFormat) {
    EXPECT_TRUE(isValidKey("MENU_PLAY"));
    EXPECT_TRUE(isValidKey("HUD_WAVE"));
    EXPECT_TRUE(isValidKey("A1"));
    EXPECT_FALSE(isValidKey(""));
    EXPECT_FALSE(isValidKey("menu_play"));
    EXPECT_FALSE(isValidKey("1KEY"));
    EXPECT_FALSE(isValidKey("HUD WAVE"));
    EXPECT_FALSE(isValidKey("HUD-WAVE"));
    EXPECT_FALSE(isValidKey("HUD.WAVE"));
}

TEST(Catalog, ExtractsPlaceholdersInOrder) {
    EXPECT_EQ(extractPlaceholders("Wave {number}"),
              (std::vector<std::string>{"number"}));
    EXPECT_EQ(extractPlaceholders("امتیاز {a} از {b} و {a}"),
              (std::vector<std::string>{"a", "b", "a"}));
    EXPECT_TRUE(extractPlaceholders("no placeholders here").empty());
    EXPECT_TRUE(extractPlaceholders("{unclosed").empty());
    EXPECT_TRUE(extractPlaceholders("{}").empty());
}

TEST(Catalog, LoadsValidFlatJson) {
    TranslationCatalog catalog;
    std::string error;
    ASSERT_TRUE(TranslationCatalog::loadFromJson(kEnglishJson, &catalog, &error)) << error;
    EXPECT_EQ(catalog.size(), 5u);
    EXPECT_TRUE(catalog.contains("HUD_WAVE"));
    ASSERT_NE(catalog.find("HUD_WAVE"), nullptr);
    EXPECT_EQ(*catalog.find("HUD_WAVE"), "Wave {number}");
    EXPECT_EQ(catalog.find("MISSING"), nullptr);
    EXPECT_EQ(catalog.keys().size(), 5u);
}

TEST(Catalog, RejectsMalformedCatalogs) {
    const char* invalid[] = {
        R"({"lowercase": "x"})",                 // invalid key
        R"({"A": "x", "A": "y"})",               // duplicate key
        R"({"A": 42})",                          // non-string value
        R"({"A": "x", "B": {"nested": "y"}})",   // nested object
        R"({"A": ["x"]})",                       // array value
        R"({"A": ""})",                          // empty value
        R"({})",                                 // empty catalog
        R"({"A": "x")",                          // malformed JSON
        R"(["A"])",                              // not an object
    };
    for (const char* json : invalid) {
        TranslationCatalog catalog;
        catalog.loadFromJson(R"({"KEEP": "kept"})", &catalog);
        std::string error;
        EXPECT_FALSE(TranslationCatalog::loadFromJson(json, &catalog, &error)) << json;
        EXPECT_FALSE(error.empty()) << json;
        // Failed loads leave the output catalog untouched.
        EXPECT_EQ(catalog.size(), 1u) << json;
        EXPECT_TRUE(catalog.contains("KEEP")) << json;
    }
}

TEST(Catalog, CompareReportsMissingKeysAndPlaceholderDrift) {
    TranslationCatalog fallback;
    TranslationCatalog catalog;
    ASSERT_TRUE(TranslationCatalog::loadFromJson(
        R"({"A": "a", "B": "b {x}", "D": "d"})", &fallback));
    ASSERT_TRUE(TranslationCatalog::loadFromJson(
        R"({"A": "aa", "B": "b {y}", "C": "c"})", &catalog));

    const std::vector<std::string> issues = compareCatalogs(catalog, fallback, "fa", "en");
    EXPECT_EQ(issues.size(), 3u);
    EXPECT_TRUE(containsIssue(issues, "key 'C'"));
    EXPECT_TRUE(containsIssue(issues, "key 'D'"));
    EXPECT_TRUE(containsIssue(issues, "key 'B'"));
    EXPECT_TRUE(containsIssue(issues, "placeholders"));
}

// --- Localization service ---------------------------------------------------

TEST(Localization, LoadsShippedCatalogsAndValidates) {
    const std::filesystem::path directory = findRepoPath("assets/localization");
    ASSERT_FALSE(directory.empty());

    Localization localization;
    LocalizationDiagnostics diagnostics;
    ASSERT_TRUE(localization.loadFromDirectory(directory, &diagnostics));
    EXPECT_TRUE(diagnostics.errors.empty());
    EXPECT_TRUE(diagnostics.warnings.empty());
    EXPECT_EQ(localization.availableLocales().size(), 2u);
    EXPECT_TRUE(localization.hasCatalog(Locale::En));
    EXPECT_TRUE(localization.hasCatalog(Locale::Fa));

    const std::vector<std::string> issues = localization.validate();
    EXPECT_TRUE(issues.empty()) << (issues.empty() ? "" : issues.front());

    EXPECT_EQ(localization.locale(), Locale::En);
    EXPECT_FALSE(localization.isRtl());
    EXPECT_EQ(localization.translate("MENU_PLAY"), "Play");
    EXPECT_TRUE(localization.missingKeys().empty());

    ASSERT_TRUE(localization.setLocale(Locale::Fa));
    EXPECT_EQ(localization.locale(), Locale::Fa);
    EXPECT_TRUE(localization.isRtl());
    EXPECT_EQ(localization.translate("MENU_PLAY"), "شروع بازی");
    EXPECT_EQ(localization.format("HUD_WAVE", {{"number", "3"}}), "موج 3");
}

TEST(Localization, RuntimeSwitchingIsInMemoryAndBumpsGeneration) {
    Localization localization;
    std::string error;
    ASSERT_TRUE(localization.loadCatalogFromJson(Locale::En, kEnglishJson, &error)) << error;
    ASSERT_TRUE(localization.loadCatalogFromJson(Locale::Fa, kPersianJson, &error)) << error;

    const std::uint64_t startGeneration = localization.generation();
    EXPECT_EQ(localization.locale(), Locale::En);
    EXPECT_EQ(localization.translate("MENU_TWO_PLAYER"), "Two-Player Co-op");

    ASSERT_TRUE(localization.setLocale(Locale::Fa));
    EXPECT_EQ(localization.localeCode(), "fa");
    EXPECT_EQ(localization.direction(), Direction::Rtl);
    EXPECT_EQ(localization.translate("MENU_TWO_PLAYER"), "بازی دونفره");
    EXPECT_EQ(localization.generation(), startGeneration + 1);

    // Switching to the already active locale is a no-op.
    ASSERT_TRUE(localization.setLocale(Locale::Fa));
    EXPECT_EQ(localization.generation(), startGeneration + 1);

    ASSERT_TRUE(localization.setLocale(Locale::En));
    EXPECT_EQ(localization.translate("MENU_TWO_PLAYER"), "Two-Player Co-op");
    EXPECT_EQ(localization.generation(), startGeneration + 2);
}

TEST(Localization, SwitchesByCodeAndRejectsUnknownOrUnloaded) {
    Localization localization;
    ASSERT_TRUE(localization.loadCatalogFromJson(Locale::En, kEnglishJson));
    ASSERT_TRUE(localization.loadCatalogFromJson(Locale::Fa, kPersianJson));

    EXPECT_TRUE(localization.setLocaleFromCode("fa"));
    EXPECT_EQ(localization.locale(), Locale::Fa);
    EXPECT_TRUE(localization.setLocaleFromCode("EN"));
    EXPECT_EQ(localization.locale(), Locale::En);
    EXPECT_FALSE(localization.setLocaleFromCode("de"));
    EXPECT_EQ(localization.locale(), Locale::En);

    Localization englishOnly;
    ASSERT_TRUE(englishOnly.loadCatalogFromJson(Locale::En, kEnglishJson));
    EXPECT_FALSE(englishOnly.setLocale(Locale::Fa));
    EXPECT_EQ(englishOnly.locale(), Locale::En);
}

TEST(Localization, FallsBackToFallbackCatalogThenKeyAndRecordsMissing) {
    Localization localization;
    ASSERT_TRUE(localization.loadCatalogFromJson(Locale::En, kEnglishJson));
    ASSERT_TRUE(localization.loadCatalogFromJson(Locale::Fa, R"({"MENU_PLAY": "شروع بازی"})"));
    ASSERT_TRUE(localization.setLocale(Locale::Fa));

    // Present in fa.
    EXPECT_EQ(localization.translate("MENU_PLAY"), "شروع بازی");
    // Missing in fa, present in fallback en.
    EXPECT_EQ(localization.translate("GAME_OVER"), "Game Over");
    EXPECT_TRUE(localization.missingKeys().empty());

    // Missing everywhere: the key itself is returned and recorded once.
    EXPECT_EQ(localization.translate("NO_SUCH_KEY"), "NO_SUCH_KEY");
    EXPECT_EQ(localization.translate("NO_SUCH_KEY"), "NO_SUCH_KEY");
    ASSERT_EQ(localization.missingKeys().size(), 1u);
    EXPECT_EQ(localization.missingKeys().front(), "NO_SUCH_KEY");

    // lookup() never records or logs.
    EXPECT_EQ(localization.lookup("ANOTHER_MISSING"), "ANOTHER_MISSING");
    EXPECT_EQ(localization.missingKeys().size(), 1u);
}

TEST(Localization, FormatsPlaceholdersAndLeavesUnknownTokens) {
    Localization localization;
    ASSERT_TRUE(localization.loadCatalogFromJson(Locale::En, kEnglishJson));
    ASSERT_TRUE(localization.loadCatalogFromJson(Locale::Fa, kPersianJson));

    EXPECT_EQ(localization.format("HUD_WAVE", {{"number", "7"}}), "Wave 7");
    EXPECT_EQ(localization.format("HUD_SCORE", {}), "Score");
    EXPECT_EQ(localization.format("HUD_WAVE", {}), "Wave {number}");

    ASSERT_TRUE(localization.setLocale(Locale::Fa));
    EXPECT_EQ(localization.format("HUD_WAVE", {{"number", "12"}}), "موج 12");
}

TEST(Localization, ValidateDetectsMissingKeysAndPlaceholderDrift) {
    Localization localization;
    ASSERT_TRUE(localization.loadCatalogFromJson(Locale::En, R"({"A": "a {n}", "B": "b"})"));
    ASSERT_TRUE(localization.loadCatalogFromJson(Locale::Fa, R"({"A": "الف {m}"})"));

    const std::vector<std::string> issues = localization.validate();
    EXPECT_EQ(issues.size(), 2u);
    EXPECT_TRUE(containsIssue(issues, "key 'A'"));
    EXPECT_TRUE(containsIssue(issues, "placeholders"));
    EXPECT_TRUE(containsIssue(issues, "key 'B'"));
}

TEST(Localization, ShippedCatalogsCoverBothScripts) {
    const std::filesystem::path directory = findRepoPath("assets/localization");
    ASSERT_FALSE(directory.empty());
    Localization localization;
    ASSERT_TRUE(localization.loadFromDirectory(directory));

    const std::string_view englishMixed = localization.lookup("HUD_SAMPLE_MIXED");
    EXPECT_NE(englishMixed.find("Cosmic Wings"), std::string_view::npos);
    EXPECT_NE(englishMixed.find("موج"), std::string_view::npos);
    EXPECT_NE(englishMixed.find("1,250"), std::string_view::npos);

    ASSERT_TRUE(localization.setLocale(Locale::Fa));
    const std::string_view persianMixed = localization.lookup("HUD_SAMPLE_MIXED");
    EXPECT_NE(persianMixed.find("امتیاز"), std::string_view::npos);
    EXPECT_NE(persianMixed.find("Wave 3"), std::string_view::npos);
    EXPECT_EQ(localization.lookup("LANGUAGE_NAME"), "فارسی");
}

// --- Text shaping -----------------------------------------------------------

TEST(TextShaper, RejectsEmptyFontListAndInvalidPixelSize) {
    TextShaper shaper;
    std::string error;
    EXPECT_FALSE(shaper.initialize({}, 32.0f, &error));
    EXPECT_FALSE(error.empty());
    EXPECT_FALSE(shaper.isInitialized());

    const std::vector<std::filesystem::path> fonts = testFonts();
    if (!fonts.empty()) {
        error.clear();
        EXPECT_FALSE(shaper.initialize(fonts, 0.0f, &error));
        EXPECT_FALSE(error.empty());
        error.clear();
        EXPECT_FALSE(shaper.initialize({fonts.front().string() + ".missing"}, 32.0f, &error));
        EXPECT_FALSE(shaper.isInitialized());
    }
}

#if defined(COSMIC_WINGS_HAS_TEXT_SHAPING)

namespace {

/// Shared fixture: shaper initialized with the shipped font stack at 32 px.
class ShaperTest : public ::testing::Test {
protected:
    void SetUp() override {
        fonts_ = testFonts();
        ASSERT_EQ(fonts_.size(), 2u) << "expected Oxanium + Vazirmatn under assets/fonts";
        std::string error;
        ASSERT_TRUE(shaper_.initialize(fonts_, 32.0f, &error)) << error;
    }

    TextShaper shaper_;
    std::vector<std::filesystem::path> fonts_;
};

}  // namespace

TEST_F(ShaperTest, LoadsFontStackAndSelectsFontsByCoverage) {
    EXPECT_EQ(shaper_.fontCount(), 2);
    EXPECT_FLOAT_EQ(shaper_.pixelSize(), 32.0f);
    EXPECT_GT(shaper_.ascent(), 0.0f);
    EXPECT_GT(shaper_.descent(), 0.0f);
    EXPECT_GT(shaper_.lineHeight(), 0.0f);
    EXPECT_NE(shaper_.fontName(0).find("Oxanium"), std::string::npos);
    EXPECT_NE(shaper_.fontName(1).find("Vazirmatn"), std::string::npos);

    // Latin primary covers ASCII; Persian falls back to Vazirmatn.
    EXPECT_EQ(shaper_.fontFor(U'A'), 0);
    EXPECT_EQ(shaper_.fontFor(U'0'), 0);
    EXPECT_EQ(shaper_.fontFor(U'س'), 1);
    EXPECT_EQ(shaper_.fontFor(U'ش'), 1);
    // Neither font covers CJK ideographs.
    EXPECT_EQ(shaper_.fontFor(static_cast<char32_t>(0x4E2D)), -1);
}

TEST_F(ShaperTest, ShapesLatinTextInVisualOrder) {
    const ShapedText text = shaper_.shape("Wave 3", Direction::Ltr);
    ASSERT_TRUE(text.valid);
    ASSERT_EQ(text.lines.size(), 1u);
    const ShapedLine& line = text.lines.front();
    EXPECT_FALSE(line.rtl);
    EXPECT_FALSE(text.usedFallback);
    ASSERT_GE(line.glyphs.size(), 5u);
    EXPECT_GT(line.width, 0.0f);
    EXPECT_FLOAT_EQ(line.baseline, shaper_.ascent());
    EXPECT_FLOAT_EQ(text.height, shaper_.lineHeight());

    // Clusters start at the first byte and never move backwards in LTR.
    EXPECT_EQ(line.glyphs.front().cluster, 0u);
    for (std::size_t i = 0; i < line.glyphs.size(); ++i) {
        EXPECT_EQ(line.glyphs[i].fontIndex, 0);
        EXPECT_GE(line.glyphs[i].x, 0.0f);
        if (i > 0) {
            EXPECT_GE(line.glyphs[i].cluster, line.glyphs[i - 1].cluster);
            EXPECT_GT(line.glyphs[i].x, line.glyphs[i - 1].x);
        }
    }
    const ShapedGlyph& last = line.glyphs.back();
    EXPECT_LE(last.x + last.advance, line.width + 0.01f);
}

TEST_F(ShaperTest, ShapesPersianWithContextualJoiningAndFallback) {
    // A single beh uses the isolated form; two behs use initial + final forms,
    // so all three glyph ids must differ (real HarfBuzz GSUB joining).
    const ShapedText isolated = shaper_.shape("ب", Direction::Rtl);
    const ShapedText joined = shaper_.shape("بب", Direction::Rtl);
    ASSERT_TRUE(isolated.valid);
    ASSERT_TRUE(joined.valid);
    ASSERT_EQ(isolated.lines.size(), 1u);
    ASSERT_EQ(joined.lines.size(), 1u);
    const ShapedLine& single = isolated.lines.front();
    const ShapedLine& pair = joined.lines.front();
    ASSERT_EQ(single.glyphs.size(), 1u);
    ASSERT_EQ(pair.glyphs.size(), 2u);

    EXPECT_TRUE(isolated.usedFallback);
    EXPECT_TRUE(joined.usedFallback);
    EXPECT_TRUE(single.rtl);
    EXPECT_TRUE(pair.rtl);
    EXPECT_EQ(single.glyphs[0].fontIndex, 1);
    EXPECT_EQ(pair.glyphs[0].fontIndex, 1);
    EXPECT_EQ(pair.glyphs[1].fontIndex, 1);

    EXPECT_NE(pair.glyphs[0].glyphId, pair.glyphs[1].glyphId);
    EXPECT_NE(single.glyphs[0].glyphId, pair.glyphs[0].glyphId);
    EXPECT_NE(single.glyphs[0].glyphId, pair.glyphs[1].glyphId);
    EXPECT_GT(pair.width, single.width);

    // Visual order for a pure RTL word: the leftmost glyph belongs to the
    // last logical character (م at byte offset 6 of "سلام"). The four
    // codepoints collapse to three glyphs because lam + alef form the
    // mandatory Arabic lam-alef ligature.
    const ShapedText salaam = shaper_.shape("سلام", Direction::Rtl);
    ASSERT_TRUE(salaam.valid);
    ASSERT_EQ(salaam.lines.size(), 1u);
    ASSERT_EQ(salaam.lines.front().glyphs.size(), 3u);
    EXPECT_EQ(salaam.lines.front().glyphs.front().cluster, 6u);
    EXPECT_EQ(salaam.lines.front().glyphs.back().cluster, 0u);
}

TEST_F(ShaperTest, AppliesBidiReorderingToMixedPersianLatinAndDigits) {
    // "امتیاز 3": RTL paragraph, the trailing digit stays to the left of the
    // word in visual order, so the leftmost glyph is the digit (byte 13:
    // six two-byte Persian letters plus one space).
    const ShapedText rtl = shaper_.shape("امتیاز 3", Direction::Rtl);
    ASSERT_TRUE(rtl.valid);
    ASSERT_EQ(rtl.lines.size(), 1u);
    const ShapedLine& rtlLine = rtl.lines.front();
    EXPECT_TRUE(rtlLine.rtl);
    ASSERT_FALSE(rtlLine.glyphs.empty());
    EXPECT_EQ(rtlLine.glyphs.front().cluster, 13u);
    EXPECT_EQ(rtlLine.glyphs.front().fontIndex, 0);  // Latin digit from primary font

    // "Wave 3 — موج 3": LTR paragraph, the Persian run is reordered but stays
    // in place between the Latin parts; the line still starts with 'W'.
    const std::string mixed = "Wave 3 \xE2\x80\x94 موج 3";
    const ShapedText ltr = shaper_.shape(mixed, Direction::Ltr);
    ASSERT_TRUE(ltr.valid);
    ASSERT_EQ(ltr.lines.size(), 1u);
    const ShapedLine& ltrLine = ltr.lines.front();
    EXPECT_FALSE(ltrLine.rtl);
    EXPECT_TRUE(ltr.usedFallback);
    ASSERT_FALSE(ltrLine.glyphs.empty());
    EXPECT_EQ(ltrLine.glyphs.front().cluster, 0u);

    bool sawPersianGlyph = false;
    for (const ShapedGlyph& glyph : ltrLine.glyphs) {
        if (glyph.fontIndex == 1) {
            sawPersianGlyph = true;
            EXPECT_GE(glyph.cluster, 11u);  // "موج" starts after "Wave 3 — "
        }
    }
    EXPECT_TRUE(sawPersianGlyph);
    EXPECT_GT(ltrLine.width, rtlLine.width * 0.5f);
}

TEST_F(ShaperTest, ShapesPersianTextWithPunctuationAndNumbers) {
    const std::string text = "امتیاز 1,250 \xE2\x80\x94 50% (موج 3)";
    const ShapedText shaped = shaper_.shape(text, Direction::Rtl);
    ASSERT_TRUE(shaped.valid);
    ASSERT_EQ(shaped.lines.size(), 1u);
    EXPECT_TRUE(shaped.lines.front().rtl);
    EXPECT_TRUE(shaped.usedFallback);
    EXPECT_GE(shaped.lines.front().glyphs.size(), 12u);
    EXPECT_GT(shaped.lines.front().width, 0.0f);

    float lastX = -1.0f;
    for (const ShapedGlyph& glyph : shaped.lines.front().glyphs) {
        EXPECT_GE(glyph.x, lastX);
        lastX = glyph.x;
    }
}

TEST_F(ShaperTest, SplitsLinesAndReportsBlockMetrics) {
    const ShapedText multi = shaper_.shape("Alpha\nBeta Two\nGamma", Direction::Ltr);
    ASSERT_TRUE(multi.valid);
    ASSERT_EQ(multi.lines.size(), 3u);
    EXPECT_FLOAT_EQ(multi.height, shaper_.lineHeight() * 3.0f);
    EXPECT_FLOAT_EQ(multi.lineHeight, shaper_.lineHeight());
    EXPECT_GT(multi.lines[0].width, 0.0f);
    EXPECT_GT(multi.lines[1].width, multi.lines[0].width);  // "Beta Two" is widest
    EXPECT_FLOAT_EQ(multi.width, multi.lines[1].width);

    const ShapedText empty = shaper_.shape("", Direction::Ltr);
    ASSERT_TRUE(empty.valid);
    EXPECT_EQ(empty.lines.size(), 1u);
    EXPECT_TRUE(empty.lines.front().glyphs.empty());
    EXPECT_FLOAT_EQ(empty.width, 0.0f);
    EXPECT_FLOAT_EQ(empty.height, shaper_.lineHeight());

    const ShapedText crlf = shaper_.shape("A\r\nB", Direction::Ltr);
    ASSERT_TRUE(crlf.valid);
    EXPECT_EQ(crlf.lines.size(), 2u);
}

TEST_F(ShaperTest, RasterizesGlyphsForAtlasUpload) {
    const ShapedText text = shaper_.shape("A", Direction::Ltr);
    ASSERT_TRUE(text.valid);
    ASSERT_EQ(text.lines.size(), 1u);
    ASSERT_FALSE(text.lines.front().glyphs.empty());
    const ShapedGlyph& glyph = text.lines.front().glyphs.front();

    GlyphBitmap bitmap;
    ASSERT_TRUE(shaper_.rasterizeGlyph(glyph.fontIndex, glyph.glyphId, &bitmap));
    EXPECT_GT(bitmap.width, 0);
    EXPECT_GT(bitmap.height, 0);
    EXPECT_GT(bitmap.bearingY, 0);
    ASSERT_EQ(bitmap.coverage.size(),
              static_cast<std::size_t>(bitmap.width) * static_cast<std::size_t>(bitmap.height));
    const auto maxCoverage =
        std::max_element(bitmap.coverage.begin(), bitmap.coverage.end());
    ASSERT_NE(maxCoverage, bitmap.coverage.end());
    EXPECT_GT(*maxCoverage, 0);

    // Space has no coverage bitmap but is still a valid glyph.
    const ShapedText space = shaper_.shape(" ", Direction::Ltr);
    ASSERT_TRUE(space.valid);
    ASSERT_FALSE(space.lines.front().glyphs.empty());
    const ShapedGlyph& spaceGlyph = space.lines.front().glyphs.front();
    GlyphBitmap spaceBitmap;
    ASSERT_TRUE(shaper_.rasterizeGlyph(spaceGlyph.fontIndex, spaceGlyph.glyphId, &spaceBitmap));
    EXPECT_EQ(spaceBitmap.width, 0);
    EXPECT_EQ(spaceBitmap.height, 0);
    EXPECT_TRUE(spaceBitmap.coverage.empty());

    // Persian glyph rasterizes from the fallback font.
    const ShapedText persian = shaper_.shape("س", Direction::Rtl);
    ASSERT_TRUE(persian.valid);
    ASSERT_FALSE(persian.lines.front().glyphs.empty());
    const ShapedGlyph& persianGlyph = persian.lines.front().glyphs.front();
    EXPECT_EQ(persianGlyph.fontIndex, 1);
    GlyphBitmap persianBitmap;
    ASSERT_TRUE(shaper_.rasterizeGlyph(persianGlyph.fontIndex, persianGlyph.glyphId,
                                       &persianBitmap));
    EXPECT_GT(persianBitmap.width, 0);
    EXPECT_GT(persianBitmap.height, 0);

    EXPECT_FALSE(shaper_.rasterizeGlyph(99, glyph.glyphId, &bitmap));
    EXPECT_FALSE(shaper_.rasterizeGlyph(glyph.fontIndex, glyph.glyphId, nullptr));
}

#else

TEST(TextShaper, ReportsUnavailableWithoutShapingLibraries) {
    TextShaper shaper;
    std::string error;
    EXPECT_FALSE(shaper.initialize({"assets/fonts/Oxanium.ttf"}, 32.0f, &error));
    EXPECT_FALSE(error.empty());
    EXPECT_FALSE(shaper.isInitialized());
    const ShapedText text = shaper.shape("A", Direction::Ltr);
    EXPECT_FALSE(text.valid);
    EXPECT_TRUE(text.lines.empty());
}

#endif
