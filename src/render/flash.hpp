#pragma once
#include "follower.hpp"
#include <limits>

namespace hmh {
// Rate-limit authored flashes in presentation time. Turning, reloading
// the track and pausing must not earn another flash in the same interval.
struct FlashGuard {
    double next = -std::numeric_limits<double>::infinity();
    bool enabled{};
    bool permit(double seconds) {
        if (!std::isfinite(seconds) || seconds <= next) return false;
        next = std::nextafter(seconds+1./lens::flashLimit,std::numeric_limits<double>::infinity());
        return true;
    }
    struct Print { float smear, fringe, edge; };
    Print frame(double seconds, bool hit, const run::Pose& pose, const Comfort& settings) {
        if (hit) enabled = settings.shake > 0 && permit(seconds);
        const float meter = float(pose.chaos);
        return {settings.shutter ? meter * lens::open : 0.f,
                settings.fringe ? meter * lens::split : 0.f,
                enabled ? float(pose.impact) * settings.shake : 0.f};
    }
};
} // namespace hmh
