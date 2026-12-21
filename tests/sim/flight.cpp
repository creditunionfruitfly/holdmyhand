#include "journey.hpp"
#include "trace.hpp"
#include "save/journey.hpp"
#include "ui/board.hpp"
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <string>

using namespace hmh;
using namespace hmh::run;
namespace {
void expect(bool ok,std::source_location at=std::source_location::current()) {
    if (!ok) throw std::runtime_error("Air course mismatch on line "+std::to_string(at.line()));
}
void cues() {
    Race race(config::seed,Route::returnDive);
    input::approach(race,Route::sky,false);
    const auto next=Race::sky;
    for (auto i=next;i<race.count();++i) {
        while (race.now.finish==Finish::live && (race.now.next<i || race.eta(i)>race.warning(i)))
            race.step(journey::clean(race));
        expect(race.now.next==i && race.now.hearts==rules::hearts);
        const auto metres=distanceAt(race.now.course);
        expect(metres>(i<Race::station ? flight::end : i<Race::returnDive ? flight::orbit : flight::clouds));
        const ui::Board opening(race);
        expect(opening.visible);
        const auto cue=race.cue(i);
        expect(opening.cue==unsigned(cue));
        // Refuse every gate in isolation. Check that we lose exactly one heart.
        auto miss=race;
        while (miss.now.next==i && miss.now.finish==Finish::live)
            miss.step({-journey::clean(miss).steer});
        expect(miss.now.mark(i).result==Result::hit && miss.now.hearts+1==rules::hearts);
        if (cue==Cue::left || cue==Cue::right) continue;
        while (!ui::Board(race).ready && race.now.next==i) race.step({});
        do {
            expect(ui::Board(race).visible && ui::Board(race).ready);
            auto trial=race;
            trial.step({0,cue==Cue::jump ? Action::jump : Action::slide});
            expect(ui::Board(trial).positioned);
            while (trial.now.next==i && trial.now.finish==Finish::live) trial.step({});
            expect(trial.now.next==i+1 && trial.now.hearts==rules::hearts);
            if (journey::clean(race).press!=Action::stride) break;
            race.step({});
        } while (race.now.next==i);
    }
}
void loop(journey::Trace& trace,unsigned seed,Route entry) {
    ui::Journey profile;
    Race race(seed,Route::returnDive);
    input::approach(race,entry,false);
    expect(!race.nextLap());
    unsigned expected=race.firstGate(),warned=expected,won=0;
    race.events.on<Approach>([&](auto e){expect(e.index==warned++);});
    race.events.on<Passed>([&](auto e){expect(e.index==expected++);});
    race.events.on<End>([&](auto e){expect(e.outcome==Finish::won);++won;});
    for (unsigned lap=0;lap<3;++lap) {
        expect(race.laps==lap && race.origin==entry);
        while (race.now.finish==Finish::live) {
            const auto last=race.now.score;
            race.step(journey::clean(race));
            trace.frame(race.now);
            expect(race.now.score>=last && race.now.hearts==rules::hearts);
            profile.observe(race,ui::Board(race).stage);
        }
        const auto end=race.now;
        expect(expected==race.count() && warned==expected && won==lap+1);
        expect(profile.reached==(entry==Route::paris ? Race::stages : 1u));
        expect(profile.records[unsigned(entry)]==end.score);
        if (entry!=Route::paris) expect(!profile.records.front());
        expect(race.nextLap() && !race.nextLap());
        const auto& s=race.now;
        expect(!s.next && !s.tick && !s.course && !race.firstGate() && s.finish==Finish::live);
        expect(s.score==end.score && s.streak==end.streak && s.hearts==end.hearts && s.chaos==end.chaos &&
               s.best==end.best && s.chain==end.chain && s.chains==end.chains && s.narrow==end.narrow);
        expect(ui::Board(race).stage==1 && !ui::Board(race).visible);
        for (unsigned j=0;j<race.count();++j) expect(s.mark(j).result==Result::ahead);
        expected=warned=0;
    }
}
}
int main() {
    cues();
    journey::Trace trace;
    for (auto entry : {Route::sky,Route::station,Route::returnDive}) {
        Race lesson(config::seed,Route::returnDive);
        input::approach(lesson,entry,true);
        while (lesson.now.finish==Finish::live) {
            lesson.step(journey::clean(lesson));
            trace.frame(lesson.now);
        }
        expect(lesson.now.finish==Finish::won && !lesson.nextLap());
    }
    for (auto origin:{Route::paris,Route::sky,Route::station})
        for (auto seed:{config::seed,config::seed+1}) loop(trace,seed,origin);
    std::cout<<"flight "<<std::hex<<trace.hash<<std::endl;
    expect(trace.hash==FLIGHT_GOLDEN);
}
