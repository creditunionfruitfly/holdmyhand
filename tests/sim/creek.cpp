#include "journey.hpp"
#include "trace.hpp"
#include "ui/board.hpp"
#include <iostream>
#include <stdexcept>

using namespace hmh;
using namespace hmh::run;

namespace {
void require(bool ok,const char* why) {
    if(!ok) throw std::runtime_error(why);
}
std::uint32_t play(unsigned seed,bool practice,int miss=-1) {
    Race a(seed,Route::australia), b(seed,Route::australia), prior(seed,Route::miami);
    if(practice) {
        input::approach(a);
        input::approach(b);
        const auto board=ui::Board(a);
        require(!board.passed && !board.visible && board.inMiami && !board.inAustralia &&
                board.count==australia::gates.size() && !a.now.score && !a.now.best &&
                distanceAt(a.now.course)<australia::start,"Bad approach");
    }
    auto warned=a.firstGate(),passed=warned;
    const auto start=a.now.tick;
    a.events.on<Approach>([&](auto e){
        require(e.index==warned++,"Duplicate warning");
        if(e.index>=Race::creek) require(distanceAt(a.now.course)>australia::end,"Warning inside the transition");
    });
    a.events.on<Passed>([&](auto e){
        require(e.index==passed++ && a.now.mark(e.index).result==e.result,"Bad resolution");
        if(e.index>=Race::creek) {
            const auto& m=a.now.creekMarks.at(e.index-Race::creek);
            require(m.frame==a.now.course && (m.gap<0)==(e.result==Result::hit),"Bad contact");
        }
        if((e.result==Result::hit)!=(int(e.index)==miss)){
            std::cerr<<"contact at "<<e.index<<" while missing "<<miss<<", seed "<<seed<<"\n";
            throw std::runtime_error("Unexpected contact");
        }
    });
    unsigned changes=0;
    bool arrived=false;
    journey::Trace x,y,early,unchanged;
    while(a.now.finish==Finish::live) {
        auto in=journey::clean(a);
        if(int(a.now.next)==miss) in={-in.steer};
        a.step(in);
        b.advance(1./config::hz,in);
        x.frame(a.now);
        y.frame(b.now);
        require(x.hash==y.hash && !a.now.stuck,"Desynchronised");
        if(!practice && a.now.course<miami::finishFrame) {
            prior.step(in);
            early.frame(prior.now);
            unchanged.frame(a.now);
            require(early.hash==unchanged.hash,"Changed prior route");
        }
        const ui::Board board(a);
        if(a.now.next>=Race::creek && distanceAt(a.now.course)<=australia::end)
            require(!board.visible && (board.inMiami!=board.inAustralia),"Ambiguous dissolve");
        if(arrived!=board.inAustralia) { ++changes; arrived=board.inAustralia; }
        if(a.now.next>=Race::creek && board.visible) {
            require(board.inAustralia && !board.inMiami && !board.inTokyo && !board.inSahara && !board.inTemple,"Missing creek cue");
            const auto xMetres=a.lateral(a.now.next);
            if(xMetres) require(xMetres<0 ? board.safeLow>0 : board.safeHigh<0,"Lane guide");
        }
        require(a.now.tick<=a.finish()+1,"No forward progress");
    }
    const ui::Board last(a);
    require(changes==1 && arrived,"Repeated or missing stage change");
    require(last.passed==last.count && !last.visible && last.inAustralia && passed==a.count() &&
            warned==passed && a.now.hearts+unsigned(miss>=0)==rules::hearts &&
            a.now.finish==Finish::won && a.now.course==australia::finishFrame,"Missing finish");
    if(miss<0 && seed==config::seed)
        std::cout<<(practice?"creek=":"australia=")<<std::hex<<x.hash<<std::dec<<" start="<<start
                 <<" ticks="<<a.now.tick-start<<" score="<<a.now.score<<" gates="<<last.count<<"\n";
    return x.hash;
}
}

int main() try {
    const auto full=play(config::seed,false), rehearsal=play(config::seed,true);
    for(unsigned i=0;i<australia::gates.size();++i) {
        play(config::seed+i+1,false);
        play(config::seed+i+1,true);
        play(config::seed,true,int(Race::creek+i));
    }
    Race lose(config::seed,Route::australia);
    input::approach(lose);
    unsigned ends{};
    lose.events.on<End>([&](End){++ends;});
    while(lose.now.finish==Finish::live) lose.step({-journey::clean(lose).steer});
    lose.step({});
    require(ends==1 && lose.now.finish==Finish::lost && !lose.now.hearts,"Missing defeat");
    return full==AUSTRALIA_GOLDEN && rehearsal==CREEK_GOLDEN ? 0 : 2;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
