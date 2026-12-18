#pragma once

#include <chrono>
#include <cstdint>

namespace cw::core {

/// Fixed-timestep accumulator. The simulation advances in constant steps,
/// independent of render timing.
class FixedTimestep final {
public:
    explicit FixedTimestep(double stepSeconds = 1.0 / 60.0) noexcept
        : step_(stepSeconds) {}

    /// Adds elapsed wall time and consumes it in fixed steps.
    /// Returns the number of simulation steps that should be run now.
    int advance(double deltaSeconds) noexcept {
        if (deltaSeconds < 0.0) {
            deltaSeconds = 0.0;
        }
        accumulator_ += deltaSeconds;
        int steps = 0;
        while (accumulator_ >= step_ && steps < maxStepsPerFrame) {
            accumulator_ -= step_;
            ++steps;
        }
        hasAdvanced_ = steps > 0;
        return steps;
    }

    double stepSeconds() const noexcept { return step_; }
    double interpolationAlpha() const noexcept {
        return step_ > 0.0 ? accumulator_ / step_ : 0.0;
    }
    bool hasAdvanced() const noexcept { return hasAdvanced_; }

    static constexpr int maxStepsPerFrame = 5;

private:
    double step_;
    double accumulator_ = 0.0;
    bool hasAdvanced_ = false;
};

/// Monotonic high-resolution wall clock in seconds.
class WallClock final {
public:
    using Clock = std::chrono::steady_clock;

    WallClock() noexcept : last_(Clock::now()) {}

    double tickSeconds() noexcept {
        const auto now = Clock::now();
        const double delta = std::chrono::duration<double>(now - last_).count();
        last_ = now;
        return delta;
    }

private:
    Clock::time_point last_;
};

}  // namespace cw::core
