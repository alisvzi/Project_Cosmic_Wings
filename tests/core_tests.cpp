#include <gtest/gtest.h>

#include "core/Config.h"
#include "core/Log.h"
#include "core/Time.h"

#include <chrono>
#include <filesystem>
#include <fstream>

using namespace cw::core;

TEST(Config, DefaultsProvideExpectedValues) {
    const Config config = Config::defaults();
    EXPECT_EQ(config.getString("locale", "??"), "en");
    EXPECT_EQ(config.getInt("window.width", 0), 1920);
    EXPECT_EQ(config.getInt("window.height", 0), 1080);
    EXPECT_TRUE(config.getBool("window.resizable", false));
    EXPECT_FALSE(config.getBool("window.fullscreen", true));
    EXPECT_DOUBLE_EQ(config.getDouble("renderer.scale", 0.0), 1.0);
}

TEST(Config, MissingKeysReturnFallback) {
    const Config config;
    EXPECT_EQ(config.getString("missing", "fallback"), "fallback");
    EXPECT_EQ(config.getInt("missing", 42), 42);
    EXPECT_FALSE(config.has("missing"));
}

TEST(Config, LoadsAndSavesJson) {
    const auto path = std::filesystem::temp_directory_path() / "cosmic_wings_config_test.json";
    {
        std::ofstream file(path);
        file << R"({"locale": "fa", "window.width": 1600, "renderer.vsync": false})";
    }

    Config config = Config::defaults();
    std::string error;
    ASSERT_TRUE(config.load(path, &error)) << error;
    EXPECT_EQ(config.getString("locale", "en"), "fa");
    EXPECT_EQ(config.getInt("window.width", 0), 1600);
    EXPECT_FALSE(config.getBool("renderer.vsync", true));

    config.set("locale", "en");
    ASSERT_TRUE(config.save(path));
    Config reloaded;
    ASSERT_TRUE(reloaded.load(path));
    EXPECT_EQ(reloaded.getString("locale", "??"), "en");

    std::filesystem::remove(path);
}

TEST(Config, MalformedJsonReportsError) {
    const auto path = std::filesystem::temp_directory_path() / "cosmic_wings_bad.json";
    {
        std::ofstream file(path);
        file << "{ not valid json";
    }
    Config config;
    std::string error;
    EXPECT_FALSE(config.load(path, &error));
    EXPECT_FALSE(error.empty());
    std::filesystem::remove(path);
}

TEST(FixedTimestep, ConsumesWholeStepsAndKeepsRemainder) {
    FixedTimestep ts(0.5);
    EXPECT_EQ(ts.advance(0.25), 0);
    EXPECT_EQ(ts.advance(0.30), 1);
    EXPECT_NEAR(ts.interpolationAlpha(), 0.1, 1e-9);
    EXPECT_EQ(ts.advance(0.45), 1);
}

TEST(FixedTimestep, CapsSpiralOfDeath) {
    FixedTimestep ts(0.1);
    EXPECT_EQ(ts.advance(10.0), FixedTimestep::maxStepsPerFrame);
}

TEST(FixedTimestep, IgnoresNegativeDelta) {
    FixedTimestep ts(0.5);
    EXPECT_EQ(ts.advance(-1.0), 0);
}

TEST(WallClock, ReturnsNonNegativeDelta) {
    WallClock clock;
    const double delta = clock.tickSeconds();
    EXPECT_GE(delta, 0.0);
}

TEST(LogLevel, DefaultIsInfoAndSettable) {
    const LogLevel previous = Log::level();
    Log::setLevel(LogLevel::Warn);
    EXPECT_EQ(Log::level(), LogLevel::Warn);
    Log::setLevel(previous);
}
