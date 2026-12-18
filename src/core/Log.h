#pragma once

#include <string_view>

namespace cw::core {

enum class LogLevel {
    Trace = 0,
    Info,
    Warn,
    Error,
};

/// Minimal leveled logger writing to stderr. Kept dependency-free so core and
/// gameplay can log without pulling in SDL3 or bgfx.
class Log final {
public:
    static void setLevel(LogLevel level) noexcept;
    static LogLevel level() noexcept;

    static void write(LogLevel level, std::string_view category, std::string_view message);

    static void trace(std::string_view category, std::string_view message);
    static void info(std::string_view category, std::string_view message);
    static void warn(std::string_view category, std::string_view message);
    static void error(std::string_view category, std::string_view message);
};

}  // namespace cw::core
