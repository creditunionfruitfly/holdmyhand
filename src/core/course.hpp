#pragma once
#include "config.hpp"
#include <algorithm>

namespace hmh {
// Integral of the opening smoothstep. The recorded animation has an
// end frame but the live track continues at the same course speed.
constexpr double distanceAt(double frame) {
    using namespace config;
    const auto t = std::max(frame,0.)/hz;
    constexpr auto ramp = rampSteps/cadence;
    const auto u = t/ramp;
    return u<1 ? takeSpeed*ramp*u*u*u*(1-u/2) : takeSpeed*(t-ramp/2);
}
} // namespace hmh
