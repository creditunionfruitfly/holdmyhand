#pragma once
#include "run/race.hpp"
#include "core/course.hpp"

namespace hmh::ui {
struct Board {
    unsigned stage{1}, passed{}, count{}, cue{}, prop{};
    double countdown{}, timing{}, line{}, safeLow{}, safeHigh{}, approach{};
    bool visible{}, ready{}, positioned{}, inTemple{}, inSahara{}, inTokyo{}, inMiami{}, inAustralia{}, inNeva{}, inPolar{};
    run::Result award{};
    double age{};
    explicit Board(const run::Race& race) {
        using namespace run;
        const auto& s = race.now;
        const auto metres=distanceAt(s.course);
        const bool flying=race.destination>=Route::sky && metres>=(flight::start+flight::end)/2;
        if (flying) {
            if (metres>=(flight::entry+flight::clouds)/2) stage=1+unsigned(Route::returnDive);
            else if (metres>=(flight::dock+flight::orbit)/2) stage=1+unsigned(Route::station);
            else stage=1+unsigned(Route::sky);
        } else if (race.ice && metres>=(polar::start+polar::end)/2) inPolar=true;
        else if (race.river && metres>=(neva::start+neva::end)/2) inNeva=true;
        else if (race.inland && metres>=(australia::start+australia::end)/2) inAustralia=true;
        else if (race.coast && metres>=(miami::start+miami::end)/2) inMiami=true;
        else if (race.city && metres>=(tokyo::start+tokyo::end)/2) inTokyo=true;
        else if (race.desert && metres>=(sahara::start+sahara::end)/2) inSahara=true;
        else if (race.journey && metres>=(hmh::temple::start+hmh::temple::end)/2) inTemple=true;
        if (!flying) stage = 1+unsigned(inPolar ? Route::polar : inNeva ? Route::neva : inAustralia ? Route::australia :
                  inMiami ? Route::miami : inTokyo ? Route::tokyo : inSahara ? Route::sahara :
                  inTemple ? Route::temple : Route::paris);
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
        constexpr auto bush=coast+unsigned(miami::Hazard::cooler)+1;
        constexpr auto pier=bush+unsigned(australia::Hazard::fire)+1;
        const unsigned shelf=pier+unsigned(neva::Hazard::hinge)+1;
        if (s.next>=Race::sky)
            prop = shelf+unsigned(polar::Hazard::fracture)+1+unsigned(flight::gates[s.next-Race::sky].hazard);
        else if (s.next>=Race::shelf)
            prop = shelf+unsigned(polar::gates[s.next-Race::shelf].hazard);
        else if (s.next>=Race::pier)
            prop = pier+unsigned(neva::gates[s.next-Race::pier].hazard);
        else if (s.next>=Race::creek)
            prop = bush+unsigned(australia::gates[s.next-Race::creek].hazard);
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
            const double edge = s.next>=Race::sky ? flight::gates[s.next-Race::sky].halfWidth :
                                s.next>=Race::shelf ? polar::gates[s.next-Race::shelf].halfWidth :
                                s.next>=Race::pier ? neva::gates[s.next-Race::pier].halfWidth :
                                s.next>=Race::creek ? australia::gates[s.next-Race::creek].halfWidth :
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
