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
    Race a(seed,true,true,true), b(seed,true,true,true), prior(seed,true,true);
    if(practice) {
        input::approach(a);
        input::approach(b);
        const auto board=ui::Board(a);
        require(!board.passed && !board.visible && board.inSahara && !board.inTokyo &&
                board.count==tokyo::gates.size() && !a.now.score && !a.now.best &&
                distanceAt(a.now.course)<tokyo::start,"Bad approach");
    }
    auto warned=a.firstGate(),passed=warned;
    const auto start=a.now.tick;
    a.events.on<Approach>([&](auto e){
        require(e.index==warned++,"Duplicate warning");
        if(e.index>=Race::streets) require(distanceAt(a.now.course)>tokyo::end,"Warning inside the transition");
    });
    a.events.on<Passed>([&](auto e){
        require(e.index==passed++,"Duplicate resolution");
        if((e.result==Result::hit)!=(int(e.index)==miss)){
            std::cerr<<"contact at "<<e.index<<" while missing "<<miss<<", seed "<<seed<<"\n";
            throw std::runtime_error("Unexpected contact");
        }
    });
    journey::Trace x,y,early,unchanged;
    while(a.now.finish==Finish::live) {
        auto in=journey::clean(a);
        if(int(a.now.next)==miss) in={-in.steer};
        a.step(in);
        b.advance(1./config::hz,in);
        x.frame(a.now);
        y.frame(b.now);
        require(x.hash==y.hash && !a.now.stuck,"Desynchronised");
        if(!practice && a.now.course<sahara::finishFrame) {
            prior.step(in);
            early.frame(prior.now);
            unchanged.frame(a.now);
            require(early.hash==unchanged.hash,"Changed prior route");
        }
        const ui::Board board(a);
        if(a.now.next>=Race::streets && board.visible)
            require(board.inTokyo && !board.inSahara && !board.inTemple,"Missing city cue");
        require(a.now.tick<=a.finish()+1,"No forward progress");
    }
    const ui::Board last(a);
    require(last.passed==last.count && !last.visible && last.inTokyo && passed==a.count() &&
            warned==passed && a.now.hearts+unsigned(miss>=0)==rules::hearts &&
            a.now.finish==Finish::won && a.now.course==tokyo::finishFrame,"Missing finish");
    if(miss<0 && seed==config::seed)
        std::cout<<(practice?"canyon=":"tokyo=")<<std::hex<<x.hash<<std::dec<<" start="<<start
                 <<" ticks="<<a.now.tick-start<<" score="<<a.now.score<<" gates="<<last.count<<"\n";
    return x.hash;
}
}

int main() try {
    const auto full=play(config::seed,false), rehearsal=play(config::seed,true);
    for(unsigned i=0;i<tokyo::gates.size();++i) {
        play(config::seed+i+1,false);
        play(config::seed+i+1,true);
        play(config::seed,true,int(Race::streets+i));
    }
    Race lose(config::seed,true,true,true);
    input::approach(lose);
    unsigned ends{};
    lose.events.on<End>([&](End){++ends;});
    while(lose.now.finish==Finish::live) lose.step({-journey::clean(lose).steer});
    lose.step({});
    require(ends==1 && lose.now.finish==Finish::lost && !lose.now.hearts,"Missing defeat");
    return full==TOKYO_GOLDEN && rehearsal==CANYON_GOLDEN ? 0 : 2;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
