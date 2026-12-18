#include "core/Log.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <ctime>

namespace cw::core {
namespace {

std::atomic<LogLevel>& levelStorage() noexcept {
    static std::atomic<LogLevel> level{LogLevel::Info};
    return level;
}

const char* levelName(LogLevel level) noexcept {
    switch (level) {
        case LogLevel::Trace: return "TRACE";
        case LogLevel::Info: return "INFO";
        case LogLevel::Warn: return "WARN";
        case LogLevel::Error: return "ERROR";
    }
    return "?";
}

}  // namespace

void Log::setLevel(LogLevel level) noexcept {
    levelStorage().store(level, std::memory_order_relaxed);
}

LogLevel Log::level() noexcept {
    return levelStorage().load(std::memory_order_relaxed);
}

void Log::write(LogLevel level, std::string_view category, std::string_view message) {
    if (static_cast<int>(level) < static_cast<int>(Log::level())) {
        return;
    }

    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        now.time_since_epoch()) %
                    1000;

    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &time);
#else
    localtime_r(&time, &local);
#endif

    std::fprintf(stderr, "[%02d:%02d:%02d.%03lld] [%s] [%.*s] %.*s\n",
                 local.tm_hour, local.tm_min, local.tm_sec,
                 static_cast<long long>(ms.count()), levelName(level),
                 static_cast<int>(category.size()), category.data(),
                 static_cast<int>(message.size()), message.data());
}

void Log::trace(std::string_view category, std::string_view message) {
    write(LogLevel::Trace, category, message);
}

void Log::info(std::string_view category, std::string_view message) {
    write(LogLevel::Info, category, message);
}

void Log::warn(std::string_view category, std::string_view message) {
    write(LogLevel::Warn, category, message);
}

void Log::error(std::string_view category, std::string_view message) {
    write(LogLevel::Error, category, message);
}

}  // namespace cw::core
