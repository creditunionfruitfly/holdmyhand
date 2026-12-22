#include "journey.hpp"
#include "trace.hpp"
#include "ui/board.hpp"
#include <iostream>
#include <stdexcept>
using namespace hmh;
using namespace hmh::run;

namespace {
void require(bool ok, const char* why) {
    if (!ok) throw std::runtime_error(why);
}

std::uint32_t play(unsigned seed, int miss=-1) {
    Race a(seed,true,true), b(seed,true,true), through(seed,true);
    journey::Trace first,second,early,prior;
    unsigned warnings{},events{},held{},slow{};
    a.events.on<Approach>([&](auto e) {
        require(e.index==warnings++, "Duplicate warning");
        if (e.index>=Race::dunes) {
            require(distanceAt(a.now.course)>sahara::end, "Cue in the desert crossing");
            const ui::Board board(a);
            require(board.inSahara && board.visible && board.prop>unsigned(quay::Prop::girder)+1+
                    unsigned(temple::Trap::darts), "Missing desert cue");
        }
    });
    a.events.on<Passed>([&](auto e) {
        require(e.index==events++, "Duplicate resolution");
        if ((int(e.index)==miss)!=(e.result==Result::hit)) {
            std::cerr<<"Unexpected result at "<<e.index<<" seed "<<seed<<" miss "<<miss<<" speed "<<a.now.speed()<<"\n";
            throw std::runtime_error("Incorrect contact");
        }
    });
    while (a.now.finish==Finish::live) {
        auto in=journey::clean(a);
        if (int(a.now.next)==miss) in={-in.steer};
        a.step(in);
        b.advance(1./config::hz,in);
        first.frame(a.now);
        first.word(a.now.stuck);
        second.frame(b.now);
        second.word(b.now.stuck);
        require(first.hash==second.hash,"Inconsistent recovery");
        if (a.now.course<temple::finishFrame) {
            through.step(in);
            early.frame(a.now);
            prior.frame(through.now);
            require(early.hash==prior.hash,"Early route changed");
        }
        require(a.now.course>=a.before.course,"Negative travel");
        if (a.now.course==a.before.course) ++held;
        if (a.before.stuck && a.now.course>a.before.course) ++slow;
        require(a.now.tick<2*sahara::finishFrame,"Held forever");
    }
    require(a.now.finish==Finish::won && a.now.next==a.count() && warnings==events &&
            events==a.count() && a.now.course==sahara::finishFrame,"Incomplete route");
    require(a.now.hearts+unsigned(miss>=0)==rules::hearts,"Heart count changed");
    const bool trapped=miss>=0 && a.cue(unsigned(miss))==Cue::jump;
    require(held==(trapped?sahara::hold:0) && slow==(trapped?sahara::release:0) && !a.now.stuck,
            "Incorrect recovery duration");
    if (miss<0 && seed==config::seed)
        std::cout<<"sahara="<<std::hex<<first.hash<<std::dec<<" ticks="<<a.now.tick
                 <<" score="<<a.now.score<<" crossing="<<events<<"\n";
    return first.hash;
}
}

void practice(unsigned seed) {
    Race race(seed,true,true), other(seed,true,true);
    input::approach(race);
    while (other.now.next<Race::dunes && other.now.finish==Finish::live) other.step(journey::clean(other));
    const ui::Board first(race);
    require(first.passed==0 && first.count==sahara::gates.size() && !first.visible &&
            first.inTemple && !first.inSahara && !race.now.score && !race.now.best,
            "Practice includes a previous score or crossing");
    require(race.now.tick==other.now.tick && race.now.course==other.now.course &&
            race.now.tether.her.x==other.now.tether.her.x && race.now.speed()==other.now.speed() &&
            distanceAt(race.now.course)<sahara::start,"Wrong lead-in");
    journey::Trace trace;
    while(race.now.finish==Finish::live) {
        race.step(journey::clean(race));
        trace.frame(race.now);
    }
    const ui::Board last(race);
    require(race.now.finish==Finish::won && last.passed==last.count && !last.visible &&
            race.now.best==last.count && race.now.hearts==rules::hearts,"Broken practice");
    if(seed==config::seed) {
        require(trace.hash==DIAL_GOLDEN,"Practice replay changed");
        std::cout<<"dial="<<std::hex<<trace.hash<<std::dec<<" start="<<other.now.tick
                 <<" ticks="<<race.now.tick-other.now.tick<<" score="<<race.now.score<<"\n";
    }
}

int main() try {
    const auto ref=play(config::seed);
    for (unsigned i=0;i<sahara::gates.size();++i) {
        play(config::seed,int(Race::dunes+i));
        play(config::seed+i+1);
        practice(config::seed+i);
    }
    // Missing one of each kind must also end the run exactly once.
    Race drip(config::seed,true,true);
    unsigned ends{};
    drip.events.on<End>([&](End) {++ends;});
    while (drip.now.finish==Finish::live)
        drip.step(drip.now.next<Race::dunes ? journey::clean(drip) : Input{-journey::clean(drip).steer});
    drip.step({});
    require(ends==1 && drip.now.finish==Finish::lost && !drip.now.hearts,"No failure");
    return ref==SAHARA_GOLDEN ? 0 : 2;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
