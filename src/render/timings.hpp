#pragma once
#include <array>
#ifdef HMH_GPU_TIMING
#include <chrono>
#endif

namespace hmh {
// CPU intervals in wall milliseconds, independent of the simulation clock.
// No clock reads or storage for normal builds.
struct FrameTimes {
    enum Mark { guides, stage, skin, ground, detail, locks, contact, contours, submit, count };
#ifdef HMH_GPU_TIMING
    using Clock = std::chrono::steady_clock;
    Clock::time_point previous;
    std::array<double,count> ms{};
    void begin() {
        ms.fill(0);
        previous = Clock::now();
    }
    void lap(Mark mark) {
        const auto t = Clock::now();
        ms[mark] += std::chrono::duration<double,std::milli>(t-previous).count();
        previous = t;
    }
#else
    void begin() {}
    void lap(Mark) {}
#endif
};
} // namespace hmh
