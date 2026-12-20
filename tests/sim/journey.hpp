#pragma once
#include "input/review.hpp"

namespace journey {
// Inputs in course frames, sampled on each fixed tick. No hazard advice
// or state is read by the production controller from these test drivers.
inline hmh::run::Input clean(const hmh::run::Race& race, bool vault = true, bool under = true) {
    return hmh::input::demo(race,vault,under);
}
inline hmh::run::Input precision(const hmh::run::Race& race) {
    auto input = clean(race);
    // Brush the waterside barrel after standing up.
    if (race.now.course >= 605 && race.now.course < 609)
        input.steer = race.mirrored ? -1 : 1;
    return input;
}
} // namespace journey
