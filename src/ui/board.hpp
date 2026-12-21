#pragma once
#include "run/race.hpp"
#include "core/course.hpp"

namespace hmh::ui {
struct Board {
    unsigned passed{}, count{}, cue{}, prop{};
    double countdown{}, timing{}, line{}, safeLow{}, safeHigh{}, approach{};
    bool visible{}, ready{}, positioned{}, inTemple{}, inSahara{}, inTokyo{}, inMiami{}, inAustralia{};
    run::Result award{};
    double age{};
    explicit Board(const run::Race& race) {
        using namespace run;
        const auto& s = race.now;
        inAustralia=race.inland && distanceAt(s.course)>=(australia::start+australia::end)/2;
        inMiami=!inAustralia && race.coast && distanceAt(s.course)>=(miami::start+miami::end)/2;
        inTokyo=!inAustralia && !inMiami && race.city && distanceAt(s.course)>=(tokyo::start+tokyo::end)/2;
        inSahara=!inAustralia && !inMiami && !inTokyo && race.desert && distanceAt(s.course)>=(sahara::start+sahara::end)/2;
        inTemple=!inAustralia && !inMiami && !inTokyo && !inSahara && race.journey && distanceAt(s.course)>=(hmh::temple::start+hmh::temple::end)/2;
        passed = s.next-race.firstGate();
        count = race.count()-race.firstGate();
        if (passed) {
            const auto& mark = s.mark(s.next-1);
            award = mark.result;
            age = s.course - mark.frame;
        }
        line = s.tether.his.x / config::dodgeMetres;
        if (s.next >= race.count()) return;
        const bool inside = s.next >= Race::boundary;
        const auto task = race.cue(s.next);
        cue = unsigned(task);
        constexpr auto first = unsigned(quay::Prop::girder)+1;
        constexpr auto salt=first+unsigned(temple::Trap::darts)+1;
        constexpr auto city=salt+unsigned(sahara::Hazard::silt)+1;
        constexpr auto coast=city+unsigned(tokyo::Hazard::wake)+1;
        if (s.next>=Race::creek)
            prop = coast+unsigned(miami::Hazard::cooler)+1+unsigned(australia::gates[s.next-Race::creek].hazard);
        else if (s.next>=Race::shore)
            prop = coast+unsigned(miami::gates[s.next-Race::shore].hazard);
        else if (s.next>=Race::streets)
            prop = city+unsigned(tokyo::gates[s.next-Race::streets].hazard);
        else if (s.next>=Race::dunes)
            prop = salt+unsigned(sahara::gates[s.next-Race::dunes].hazard);
        else prop = inside ? first+unsigned(temple::gates[s.next-Race::boundary].trap)
                           : unsigned(quay::crossings[s.next].prop);
        countdown = race.eta(s.next);
        const auto warn = race.warning(s.next);
        approach = std::clamp(1 - countdown / warn,0.,1.);
        visible = countdown <= warn;
        if (!visible) return;
        const bool jump = task == Cue::jump;
        if (jump || task == Cue::slide) {
            const auto& move = jump ? rules::leap : rules::duck;
            const double start = move.peak-move.first + rules::assist;
            timing = std::clamp(1 - countdown / start,0.,1.);
            ready = countdown <= start;
            positioned = s.move.kind == (jump ? Action::jump : Action::slide);
        } else {
            const double centre = race.lateral(s.next);
            const double edge = s.next>=Race::creek ? australia::gates[s.next-Race::creek].halfWidth :
                                s.next>=Race::shore ? miami::gates[s.next-Race::shore].halfWidth :
                                s.next>=Race::streets ? tokyo::gates[s.next-Race::streets].halfWidth :
                                s.next>=Race::dunes ? sahara::stoneRadius : inside ? temple::stoneRadius :
                quay::crossings[s.next].prop==quay::Prop::piano ? quay::caseWidth/2 : quay::barrelLength/2;
            safeLow = -1;
            safeHigh = 1;
            if (centre < 0) safeLow = (centre + edge + rules::radius)/config::dodgeMetres;
            if (centre > 0) safeHigh = (centre - edge - rules::radius)/config::dodgeMetres;
            const auto lead = s.tether.her.x / config::dodgeMetres;
            positioned = line >= safeLow && line <= safeHigh && lead >= safeLow && lead <= safeHigh;
            ready = !positioned;
        }
    }
};
} // namespace hmh::ui
