#pragma once

// Replay math runs only on fixed steps. No wall time, rand(), contracted
// operations or std transcendental functions. Keep interpolation out of state.
namespace hmh {
constexpr double interpolate(double previous, double current, double alpha) {
    return previous + (current - previous) * alpha;
}
} // namespace hmh
