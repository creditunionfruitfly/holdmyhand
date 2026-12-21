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
std::uint32_t trace(unsigned seed,bool practice,int miss=-1) {
    Race a(seed,Route::neva), b(seed,Route::neva), inland(seed,Route::australia);
    if (practice) {
        input::approach(a);
        input::approach(b);
        const ui::Board board(a);
        check(board.inAustralia && !board.inNeva && !board.visible && !board.passed &&
              board.count==neva::gates.size() && !a.now.score && distanceAt(a.now.course)<neva::start,
              "Practice must begin before the dissolve");
    }
    const auto start=a.now.tick;
    unsigned warned=a.firstGate(),passed=warned,changes=0,ends=0;
    bool city=false,smile=false;
    a.events.on<Approach>([&](auto e){
        check(e.index==warned++,"Unexpected warning");
        if(e.index>=Race::pier) check(distanceAt(a.now.course)>neva::end,"Early cue");
    });
    a.events.on<Passed>([&](auto e){
        check(e.index==passed++ && a.now.mark(e.index).result==e.result,"Contact order");
        if(e.index<Race::pier) return;
        const auto& contact=a.now.pierMarks.at(e.index-Race::pier);
        check(contact.frame==a.now.course && (contact.gap<0)==(e.result==Result::hit),"Footprint mismatch");
        check((e.result==Result::hit)==(int(e.index)==miss),"Wrong hit");
    });
    a.events.on<End>([&](End){++ends;});
    journey::Trace x,y,old,through;
    while (a.now.finish==Finish::live) {
        auto key=journey::clean(a);
        if(int(a.now.next)==miss) key={-key.steer};
        a.step(key);
        b.advance(1./config::hz,key);
        x.frame(a.now);
        y.frame(b.now);
        check(x.hash==y.hash && a.now.tick<=a.finish()+1,"Clock divergence");
        if(!practice && a.now.course<australia::finishFrame) {
            inland.step(key);
            old.frame(inland.now);
            through.frame(a.now);
            check(old.hash==through.hash,"Earlier route changed");
        }
        const ui::Board board(a);
        if(city!=board.inNeva) { ++changes; city=board.inNeva; }
        if(a.now.next<Race::pier) continue;
        check((board.inNeva!=board.inAustralia) && !board.inMiami && !board.inTokyo &&
              !board.inTemple && !board.inSahara,"Ambiguous stage");
        if(board.visible) {
            check(city && distanceAt(a.now.course)>neva::end,"HUD inside dissolve");
            const auto lane=a.lateral(a.now.next);
            if(lane) check(lane<0 ? board.safeLow>0 : board.safeHigh<0,"Incorrect open side");
        }
        if(a.now.next<a.count() && neva::gates[a.now.next-Race::pier].hazard==neva::Hazard::bitts &&
           a.now.glance.kind==Reaction::amusement && a.now.glance.start>=a.now.mark(a.now.next-1).frame)
            smile=true;
    }
    const ui::Board board(a);
    check(a.now.finish==Finish::won && a.now.course==neva::finishFrame && changes==1 &&
          city && passed==a.count() && warned==passed && board.count==board.passed &&
          !board.visible && ends==1 && a.now.hearts+unsigned(miss>=0)==rules::hearts,"Bad arrival");
    if(miss<0) check(smile,"No laugh after the ball");
    if(miss<0 && seed==config::seed)
        std::cout<<(practice?"pier=":"neva=")<<std::hex<<x.hash<<std::dec<<" start="<<start
                 <<" ticks="<<a.now.tick-start<<" score="<<a.now.score<<" gates="<<board.count<<"\n";
    return x.hash;
}
}
int main() try {
    auto longRun=trace(config::seed,false),shortRun=trace(config::seed,true);
    for(unsigned i=0;i<neva::gates.size();++i) {
        trace(config::seed+i+1,false);
        trace(config::seed+i+1,true);
        trace(config::seed,true,int(Race::pier+i));
    }
    Race lost(config::seed,Route::neva);
    input::approach(lost);
    while (lost.now.finish==Finish::live) lost.step({-journey::clean(lost).steer});
    const auto tick=lost.now.tick;
    lost.step({});
    check(lost.now.finish==Finish::lost && !lost.now.hearts && lost.now.tick==tick,"Defeat must freeze");
    return longRun==NEVA_GOLDEN && shortRun==PIER_GOLDEN ? 0 : 2;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
