#include "journey.hpp"
#include "trace.hpp"
#include "ui/board.hpp"
#include <iostream>

using namespace hmh;
using namespace hmh::run;

namespace {
void check(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}
// The replay presses at the start of the fitted wind-up. A player can
// press earlier, as soon as the prompt changes from "Get ready".
void actionWindows(bool practice) {
    Race route(config::seed,Route::polar);
    if (practice) input::approach(route);
    for (unsigned i=Race::shelf;i<route.count();++i) {
        while (route.now.next<i && route.now.finish==Finish::live)
            route.step(journey::clean(route));
        check(route.now.next==i && route.now.hearts==rules::hearts,"Bad cue approach");
        const auto cue=route.cue(i);
        if (cue!=Cue::jump && cue!=Cue::slide) continue;
        const auto action=cue==Cue::jump ? Action::jump : Action::slide;
        const auto& clip=cue==Cue::jump ? rules::leap : rules::duck;
        const auto first=clip.peak-clip.first+rules::assist;
        // Fork the clean approach at each possible input tick. No listeners
        // are attached to this race, so each trial is independent.
        for (;;) {
            const ui::Board hud(route);
            check(route.now.next==i && hud.ready==(route.eta(i)<=first),"Wrong prompt timing");
            if (hud.ready) {
                check(hud.visible && !hud.positioned && hud.cue==unsigned(cue),"Hidden action cue");
                auto trial=route;
                trial.step({0,action});
                check(ui::Board(trial).positioned,"Action not acknowledged");
                while (trial.now.next==i && trial.now.finish==Finish::live) trial.step({});
                check(trial.now.next==i+1 && trial.now.hearts==rules::hearts,"Action window has a gap");
            }
            if (journey::clean(route).press==action) {
                check(hud.ready,"Replay preceded the action cue");
                break;
            }
            route.step({});
        }
    }
}
std::uint32_t traverse(unsigned seed,bool practice,int miss=-1) {
    Race race(seed,Route::polar), paced(seed,Route::polar), previous(seed,Route::neva);
    if(practice) {
        input::approach(race);
        input::approach(paced);
        const ui::Board board(race);
        check(board.inNeva && !board.inPolar && !board.visible && !board.passed &&
              board.count==polar::gates.size() && race.now.next==Race::shelf &&
              !race.now.score && distanceAt(race.now.course)<polar::start,
              "Practice must start in the wake");
    }
    const auto start=race.now.tick;
    unsigned warned=race.firstGate(),passed=warned,changes=0,ends=0;
    bool onIce=false;
    race.events.on<Approach>([&](auto e){
        check(e.index==warned++,"Unexpected warning");
        if(e.index>=Race::shelf) check(distanceAt(race.now.course)>polar::end,"Early cue");
    });
    race.events.on<Passed>([&](auto e){
        check(e.index==passed++ && race.now.mark(e.index).result==e.result,"Contact order");
        check((e.result==Result::hit)==(int(e.index)==miss),"Wrong hit");
        if(e.index<Race::shelf) return;
        const auto& mark=race.now.shelfMarks.at(e.index-Race::shelf);
        check(mark.frame==race.now.course && (mark.gap<0)==(e.result==Result::hit),"Footprint mismatch");
    });
    race.events.on<End>([&](End){++ends;});
    journey::Trace a,b,old,through;
    while (race.now.finish==Finish::live) {
        auto key=journey::clean(race);
        if(int(race.now.next)==miss) key={-key.steer};
        race.step(key);
        paced.advance(.5/config::hz,key);
        paced.advance(.5/config::hz,{key.steer});
        a.frame(race.now);
        b.frame(paced.now);
        check(a.hash==b.hash && race.now.tick<=race.finish()+1,"Clock divergence");
        if(!practice && race.now.course<neva::finishFrame) {
            previous.step(key);
            old.frame(previous.now);
            through.frame(race.now);
            check(old.hash==through.hash,"Earlier route changed");
        }
        const ui::Board board(race);
        if(onIce!=board.inPolar) { ++changes; onIce=board.inPolar; }
        if(race.now.next<Race::shelf) continue;
        check(board.inPolar!=board.inNeva && !board.inAustralia && !board.inMiami &&
              !board.inTokyo && !board.inTemple && !board.inSahara,"Ambiguous stage");
        if(board.visible) {
            check(onIce && distanceAt(race.now.course)>polar::end,"HUD inside dissolve");
            const auto lane=race.lateral(race.now.next);
            if(lane) check(lane<0 ? board.safeLow>0 : board.safeHigh<0,"Incorrect open side");
            check(board.prop==unsigned(neva::Hazard::hinge)+1+unsigned(australia::Hazard::fire)+1+
                unsigned(miami::Hazard::cooler)+1+unsigned(tokyo::Hazard::wake)+1+
                unsigned(sahara::Hazard::silt)+1+unsigned(temple::Trap::darts)+1+
                unsigned(quay::Prop::girder)+1+unsigned(polar::gates.at(race.now.next-Race::shelf).hazard),
                "Wrong cue label");
        }
    }
    const ui::Board board(race);
    check(race.now.finish==Finish::won && race.now.course==polar::finishFrame && changes==1 &&
          onIce && passed==race.count() && warned==passed && board.count==board.passed &&
          !board.visible && ends==1 && race.now.hearts+unsigned(miss>=0)==rules::hearts,"Bad arrival");
    if(miss<0 && seed==config::seed)
        std::cout<<(practice?"shelf=":"polar=")<<std::hex<<a.hash<<std::dec<<" start="<<start
                 <<" ticks="<<race.now.tick-start<<" score="<<race.now.score<<" gates="<<board.count<<"\n";
    return a.hash;
}
}
int main() try {
    actionWindows(false);
    actionWindows(true);
    auto longRun=traverse(config::seed,false),shortRun=traverse(config::seed,true);
    for(unsigned i=0;i<polar::gates.size();++i) {
        traverse(config::seed+i+1,false);
        traverse(config::seed+i+1,true);
        traverse(config::seed,true,int(Race::shelf+i));
    }
    Race lost(config::seed,Route::polar);
    input::approach(lost);
    while (lost.now.finish==Finish::live) lost.step({-journey::clean(lost).steer});
    const auto tick=lost.now.tick;
    lost.step({});
    check(lost.now.finish==Finish::lost && !lost.now.hearts && lost.now.tick==tick,"Defeat must freeze");
    return longRun==POLAR_GOLDEN && shortRun==SHELF_GOLDEN ? 0 : 2;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
