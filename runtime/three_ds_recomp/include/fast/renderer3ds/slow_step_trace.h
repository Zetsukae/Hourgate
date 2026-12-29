#pragma once

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace Fast::Renderer3ds {

// Names the renderer steps behind a stopped picture: a step above 40 ms is
// always logged, next to the presentation gap it caused. A lower limit, and the
// steps too frequent to time in a normal session (one per draw), need
// TRIAEVUM_SLOW_STEP_MS=<threshold>; a negative one logs nothing.
[[nodiscard]] inline bool SlowStepsRequested() noexcept {
    static const bool requested = [] {
        const char* value = std::getenv("TRIAEVUM_SLOW_STEP_MS");
        return value != nullptr && *value != '\0';
    }();
    return requested;
}

[[nodiscard]] inline double SlowStepThresholdMilliseconds() noexcept {
    static const double threshold = [] {
        return SlowStepsRequested() ? std::atof(std::getenv("TRIAEVUM_SLOW_STEP_MS")) : 40.0;
    }();
    return threshold;
}

// Successive marks attribute the time since the previous mark (or the start)
// to the named step.
class SlowStepTrace {
public:
    explicit SlowStepTrace(std::string_view scope, bool frequent = false) noexcept
        : mScope(scope), mEnabled(SlowStepThresholdMilliseconds() >= 0.0 && (!frequent || SlowStepsRequested())) {
        if (mEnabled) mLast = std::chrono::steady_clock::now();
    }

    void Mark(std::string_view step) noexcept {
        if (!mEnabled) return;
        const auto now = std::chrono::steady_clock::now();
        const double milliseconds = std::chrono::duration<double, std::milli>(now - mLast).count();
        if (milliseconds > SlowStepThresholdMilliseconds())
            std::fprintf(stderr, "TRIAEVUM_SLOW_STEP scope=%.*s step=%.*s ms=%.1f\n",
                         static_cast<int>(mScope.size()), mScope.data(),
                         static_cast<int>(step.size()), step.data(), milliseconds);
        mLast = std::chrono::steady_clock::now();
    }

private:
    std::string_view mScope;
    bool mEnabled;
    std::chrono::steady_clock::time_point mLast{};
};

// One step covering the scope's lifetime.
class SlowStepScope {
public:
    explicit SlowStepScope(std::string_view step, bool frequent = false) noexcept : mTrace(step, frequent) {}
    ~SlowStepScope() { mTrace.Mark("total"); }
    SlowStepScope(const SlowStepScope&) = delete;
    SlowStepScope& operator=(const SlowStepScope&) = delete;

private:
    SlowStepTrace mTrace;
};

} // namespace Fast::Renderer3ds
