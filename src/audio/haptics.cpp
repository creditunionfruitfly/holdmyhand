#include "live.hpp"
#include <algorithm>
#include <cmath>

namespace hmh::audio {
Rumble haptics(double tension, double impact, double strength) {
    const auto unit = [](double x) {
        return std::isfinite(x) ? float(std::clamp(x, 0., 1.)) : 0.f;
    };
    return {unit(tension) * unit(strength), unit(impact) * unit(strength)};
}
} // namespace hmh::audio
