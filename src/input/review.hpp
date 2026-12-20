#pragma once
#include "run/race.hpp"

namespace hmh::input {
// Recorded controls used only for the explicit smoke run and replay tests.
inline run::Input demo(const run::Race& race, bool vault=true, bool under=true) {
    using namespace run;
    const auto t=race.now.course;
    const auto crossed=[&](double at){return t>=at && race.before.course<at;};
    double x=0;
    for (auto pulse : rules::demoSteer)
        if (t>=pulse.start && t<pulse.end) x=pulse.axis;
    const auto button=vault && crossed(rules::demoJump) ? Action::jump :
        under && crossed(rules::demoSlide) ? Action::slide : Action::stride;
    return {race.mirrored ? -x : x,button};
}
} // namespace hmh::input
