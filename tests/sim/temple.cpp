#include "journey.hpp"
#include "core/course.hpp"
#include "ui/board.hpp"
#include "trace.hpp"
#include "run/pose.hpp"
#include <iostream>
#include <stdexcept>

using namespace hmh;
using namespace hmh::run;
namespace {
void expect(bool ok, const char* label) {
    if (!ok) throw std::runtime_error(label);
}

std::uint32_t play(std::uint32_t seed) {
    Race a(seed,true), b(seed,true), shortRun(seed);
    unsigned cues=0, clears=0, lost=0;
    a.events.on<Approach>([&](Approach e){
        expect(e.index==cues++, "Skipped approach");
        if (e.index>=Race::boundary)
            expect(distanceAt(a.now.course)>temple::end, "Cue in crossing span");
    });
    a.events.on<Passed>([&](Passed e){
        expect(e.index==clears++, "Duplicate gate");
        if (e.result==Result::hit) {
            std::cerr<<"hit "<<e.index<<" at "<<a.now.course<<" move "<<a.now.move.frame
                     <<" x "<<a.now.tether.her.x<<' '<<a.now.tether.his.x<<'\n';
            ++lost;
        }
    });
    journey::Trace x,y,p;
    double metres{};
    while (a.now.finish==Finish::live) {
        const auto in=journey::clean(a);
        a.step(in);
        b.advance(1./config::hz,in);
        x.frame(a.now);
        y.frame(b.now);
        expect(x.hash==y.hash,"Frame mismatch");
        if (a.now.course<config::lastFrame) {
            shortRun.step(in);
            p.frame(shortRun.now);
            expect(p.hash==x.hash,"Paris replay changed before the seam");
        }
        const auto next=distanceAt(a.now.course);
        expect(next>metres && next<=temple::last+config::takeSpeed/config::hz,"Stalled course");
        metres=next;
        const Pose pose(a,a.alpha());
        expect(pose.dominant().frame<=config::lastFrame,"Animation out of bounds");
        const ui::Board board(a);
        if (board.passed>=Race::boundary && board.visible) {
            expect(board.prop>unsigned(quay::Prop::girder),"Stale prop");
            if (board.cue==unsigned(Cue::left)) expect(board.safeHigh<0,"Left clearance");
            if (board.cue==unsigned(Cue::right)) expect(board.safeLow>0,"Right clearance");
        }
    }
    expect(!lost && a.now.hearts==rules::hearts && a.now.finish==Finish::won,"Journey incomplete");
    expect(cues==a.count() && cues==clears && a.now.best==cues,"Lost streak at seam");
    expect(a.now.course==temple::finishFrame && a.now.meter()==1,"Meter capacity or finish");
    if (seed==config::seed)
        std::cout<<"journey="<<std::hex<<x.hash<<std::dec<<" steps="<<a.now.tick
                 <<" score="<<a.now.score<<" metres="<<metres<<std::endl;
    return x.hash;
}
}

int main() {
    const auto first=play(config::seed);
    bool variation=false;
    for (unsigned i=1;i<=temple::gates.size();++i)
        variation|=play(config::seed+i)!=first;
    expect(variation,"Seed variation missing");

    // Deliberately miss each mechanism in isolation. The matching
    // crossing must register the only hit.
    for (unsigned index=Race::boundary;index<Race::boundary+temple::gates.size();++index) {
        Race r(config::seed,true);
        while (r.now.finish==Finish::live) {
            auto in=journey::clean(r);
            if (r.now.next==index) {
                in.press=Action::stride;
                in.steer=-in.steer;
            }
            r.step(in);
        }
        expect(r.now.mark(index).result==Result::hit,"Missed mechanism not registered");
        expect(r.now.hearts+1==rules::hearts && r.now.finish==Finish::won,"Unfair follow-up after hit");
    }
    Race idle(config::seed,true);
    while (idle.now.finish==Finish::live)
        idle.step(idle.now.next<Race::boundary ? journey::clean(idle) : Input{});
    expect(idle.now.finish==Finish::lost && idle.now.hearts==0,"Temple must be playable, including loss");
    expect(first==JOURNEY_GOLDEN,"Journey replay changed");
}
