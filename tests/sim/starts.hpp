#pragma once
#include "input/review.hpp"
#include "save/journey.hpp"
#include "ui/board.hpp"
#include <stdexcept>
#include <source_location>
#include <string>

namespace hmh::starts {
inline void verify() {
    using namespace run;
    constexpr auto last=Race::stages;
    const auto insist=[](bool ok,std::source_location where=std::source_location::current()) {
        if (!ok) throw std::runtime_error("Journey progress or checkpoint mismatch at "+std::to_string(where.line()));
    };
    ui::Journey log;
    insist(log.open(1,last,false) && !log.canPractice(last,true));
    insist(!log.open(0,last,true) && !log.open(last+1,last,true));
    log.failed=last;
    insist(log.canPractice(last,false) && !log.open(last,last,false));
    log.failed=0;
    for (unsigned i=1;i<last;++i)
        insist(!log.open(i+1,last,false) && log.open(i+1,last,true)==(i<Race::places));

    for (unsigned i=last;i--;) {
        const auto origin=Route(i);
        for (bool practice : {false,true}) {
            Race race(config::seed,Route(last-1));
            input::approach(race,origin,practice);
            const ui::Board start(race);
            const auto end=practice ? i+1 : last;
            insist(!start.passed && !race.now.score && !start.visible && race.firstGate()==Race::boundaries[i]);
            insist(start.stage==(i ? i : 1) && start.count==Race::boundaries[end]-Race::boundaries[i]);
            ui::Journey local;
            if (practice) local.failed=i+1;
            unsigned visited=start.stage;
            while (race.now.finish==Finish::live) {
                race.step(input::demo(race));
                const ui::Board board(race);
                insist(board.stage==visited || board.stage==visited+1);
                visited=board.stage;
                local.observe(race,visited);
                if (practice || i) insist(local.reached==1 && local.records[0]==0);
                else insist(local.reached==visited && local.records[0]==race.now.score);
            }
            insist(race.now.hearts==rules::hearts && race.now.finish==Finish::won);
            insist(visited==end && race.now.course==Race::finishes[end-1]);
            insist(local.records[i]==(practice ? 0u : race.now.score) && !local.failed);
            if (!practice && i==0) log=local;
        }
        Race lost(config::seed,Route(last-1));
        input::approach(lost,origin,false);
        while (lost.now.finish==Finish::live) lost.step({-input::demo(lost).steer});
        insist(lost.now.finish==Finish::lost);
        log.observe(lost,ui::Board(lost).stage);
        insist(log.failed==i+1 && log.canPractice(last,true));
    }
    insist(!log.open(last,last,false) && log.open(Race::places,last,false));
    insist(log.reached==last && log.failed==1 && log.records.front()>0);
}
} // namespace hmh::starts
