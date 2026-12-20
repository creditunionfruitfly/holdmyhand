#pragma once
#include "run/race.hpp"

namespace journey {
// Inputs in course frames, sampled on each fixed tick. No hazard advice
// or state is read by the production controller from these test drivers.
inline hmh::run::Input clean(const hmh::run::Race& race, bool vault = true, bool under = true) {
    using namespace hmh::run;
    const auto t = race.now.course;
    const auto crossed = [&](double at) { return t >= at && race.before.course < at; };
    double x = t >= 94 && t < 127 ? -1 : t >= 217 && t < 268 ? 1 :
               t >= 329 && t < 352 ? -1 : 0;
    auto button = vault && crossed(327) ? Action::jump :
                  under && crossed(466) ? Action::slide : Action::stride;
    return {race.mirrored ? -x : x, button};
}
} // namespace journey
