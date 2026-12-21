#pragma once
#include "run/race.hpp"
#include <stdexcept>

namespace hmh::input {
// Deterministic inputs for smoke tests, replays and the practice lead-in.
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
        const auto press=race.at(i) - (clip.peak-clip.first);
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

// Prepare the previous exit before binding an output host. Run the real course
// so the speed, dodge, look, grip and wall clock of the score line up. No
// automatic actions run once the player receives control.
inline void approach(run::Race& race,run::Route entry,bool practice) {
    using run::Race;
    if (race.now.tick || entry>race.destination)
        throw std::logic_error("Invalid Journey start");
    const auto first=Race::boundaries.at(unsigned(entry));
    while (race.now.next<first && race.now.finish==run::Finish::live)
        race.step(demo(race));
    if (race.now.next!=first || race.now.hearts!=run::rules::hearts ||
        race.now.course>=race.at(first))
        throw std::logic_error("Could not reach the selected transition");
    race.origin=entry;
    race.practice=practice;
    for (auto* pose:{&race.before,&race.now}) {
        pose->streak=pose->best=pose->chain=pose->chains=pose->score=pose->narrow=0;
    }
    race.release();
}
inline void approach(run::Race& race) {
    approach(race,race.destination,true);
}
} // namespace hmh::input
