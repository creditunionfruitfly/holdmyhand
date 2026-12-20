#pragma once
#include "run/race.hpp"
#include "core/course.hpp"

namespace hmh::ui {
struct Board {
    unsigned passed{}, cue{}, prop{};
    double countdown{}, timing{}, line{}, safeLow{}, safeHigh{}, approach{};
    bool visible{}, ready{}, positioned{}, inTemple{};
    run::Result award{};
    double age{};
    explicit Board(const run::Race& race) {
        using namespace run;
        const auto& s = race.now;
        inTemple=race.journey && distanceAt(s.course)>=(hmh::temple::start+hmh::temple::end)/2;
        passed = s.next;
        if (passed) {
            const auto& mark = s.mark(passed-1);
            award = mark.result;
            age = s.course - mark.frame;
        }
        line = s.tether.his.x / config::dodgeMetres;
        if (passed >= race.count()) return;
        const bool inside = passed >= Race::boundary;
        const auto task = race.cue(passed);
        cue = unsigned(task);
        prop = inside ? unsigned(quay::Prop::girder)+1+unsigned(temple::gates[passed-Race::boundary].trap)
                      : unsigned(quay::crossings[passed].prop);
        countdown = race.eta(passed);
        const auto warn = race.warning(passed);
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
            const double centre = race.lateral(passed);
            const double edge = inside ? temple::stoneRadius :
                quay::crossings[passed].prop==quay::Prop::piano ? quay::caseWidth/2 : quay::barrelLength/2;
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
