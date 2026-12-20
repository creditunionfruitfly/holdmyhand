#pragma once
#include "run/race.hpp"

namespace hmh::input {
// Recorded controls used only for the explicit smoke run and replay tests.
inline run::Input demo(const run::Race& race, bool vault=true, bool under=true) {
    using namespace run;
    const auto t=race.now.course;
    if (race.journey && race.now.next>=Race::boundary && race.now.next<race.count()) {
        const auto i=race.now.next;
        const auto cue=race.cue(i);
        if (race.eta(i)>race.warning(i)) return {};
        if (cue==Cue::left || cue==Cue::right) return {cue==Cue::left ? -1. : 1.};
        const bool jump=cue==Cue::jump;
        const auto& clip=jump ? rules::leap : rules::duck;
        const auto press=temple::gates[i-Race::boundary].frame - (clip.peak-clip.first);
        if (race.before.course<press && t>=press && (jump ? vault : under))
            return {0,jump ? Action::jump : Action::slide};
        return {};
    }
    const auto crossed=[&](double at){return t>=at && race.before.course<at;};
    double x=0;
    for (auto pulse : rules::demoSteer)
        if (t>=pulse.start && t<pulse.end) x=pulse.axis;
    const auto button=vault && crossed(rules::demoJump) ? Action::jump :
        under && crossed(rules::demoSlide) ? Action::slide : Action::stride;
    return {race.mirrored ? -x : x,button};
}
} // namespace hmh::input
