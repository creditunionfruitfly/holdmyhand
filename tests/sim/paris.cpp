#include "journey.hpp"
#include "run/pose.hpp"
#include <bit>
#include <iostream>
#include <stdexcept>

using namespace hmh;
using namespace hmh::run;
namespace {
void expect(bool ok) {
    if (!ok) throw std::runtime_error("Paris run failed");
}
struct Trace {
    std::uint32_t hash{config::offsetBasis};
    void word(std::uint64_t n) {
        for (unsigned i = 0; i < sizeof(n); ++i) {
            hash = (hash ^ (n & 255u)) * config::prime;
            n >>= 8;
        }
    }
    void frame(const State& s) {
        word(s.tick); word(s.hearts); word(s.chaos); word(s.score); word(s.streak);
        word(unsigned(s.glance.kind)); word(std::bit_cast<std::uint64_t>(s.glance.start));
        word(s.chain); word(s.next); word(unsigned(s.finish)); word(unsigned(s.move.kind));
        const auto& t = s.tether;
        for (double v : {s.course, s.move.frame, s.impact, t.her.x, t.his.x,
                         t.load.gap, t.load.force, t.tension})
            word(std::bit_cast<std::uint64_t>(v));
    }
};

std::uint32_t clean(std::uint32_t value) {
    Race r(value), copy(value);
    auto& s = r.now;
    unsigned approaches{}, clears{}, end{}, pulls{};
    r.events.on<Approach>([&](Approach a) { expect(a.index == approaches++); });
    r.events.on<Passed>([&](Passed p) { expect(p.index == clears++ && p.bonus > 0); });
    r.events.on<End>([&](End e) { expect(e.outcome == Finish::won); ++end; });
    r.events.on<Pull>([&](Pull e) { expect(e.tension >= 0 && e.tension <= 1); ++pulls; });
    Trace a,b;
    while (s.finish == Finish::live) {
        const auto input = journey::clean(r);
        r.step(input);
        copy.advance(1./config::hz,input);
        a.frame(s);
        b.frame(copy.now);
        expect(a.hash == b.hash && s.tick <= config::lastFrame);
    }
    r.step({1,Action::jump});
    expect(end == 1 && approaches == s.marks.size() && clears == approaches && pulls == s.tick);
    expect(s.hearts == rules::hearts && s.best == clears && s.course == config::lastFrame);
    expect(s.speed() > 1 && s.chainSize() > rules::combo && s.multiplier() > 1);
    std::cout << "mirror=" << r.mirrored << " tick=" << s.tick << " points=" << s.score
              << " paris=" << std::hex << a.hash << std::dec << '\n';
    return a.hash;
}
}

int main() {
    const auto first = clean(config::seed);
    auto seed = config::seed;
    while (!Race(++seed).mirrored) {}
    expect(clean(seed) != first);
    Race idle;
    idle.advance(1,{});
    expect(idle.now.tick == config::hz * config::maxFrame);
    while (idle.now.finish == Finish::live) idle.step({});
    expect(idle.now.finish == Finish::lost && idle.now.hearts == 0 && idle.now.next == rules::hearts);
    for (bool jump : {true,false}) {
        Race r;
        while (r.now.finish == Finish::live) {
            r.step(journey::clean(r,!jump,jump));
            if (r.now.impact == 1)
                expect(!r.now.chaos && !r.now.streak && !r.now.chain);
        }
        expect(r.now.finish == Finish::won && r.now.hearts == rules::hearts-1);
        expect(r.now.marks[jump ? 4 : 6].result == Result::hit);
    }
    Race tight;
    while (!tight.now.next) tight.step({tight.now.tick >= 94 && tight.now.tick < 106 ? -1. : 0.});
    expect(tight.now.narrow == 1 && tight.now.marks[0].result == Result::nearMiss);
    for (double side : {-1.,1.}) {
        Race tap, expected;
        tap.advance(.5/config::hz,{.tap=side});
        expect(!tap.now.tick);
        tap.advance(config::maxFrame,{});
        expected.step({side});
        while (expected.now.tick < tap.now.tick) expected.step({});
        Trace x,y;
        x.frame(expected.now);
        y.frame(tap.now);
        expect(x.hash == y.hash);
        Race reverse, opposite;
        reverse.advance(0,{.tap=side});
        reverse.advance(1./config::hz,{-side});
        opposite.step({-side});
        expect(reverse.now.tether.his.x == opposite.now.tether.his.x);
        Race paused, idle;
        paused.advance(0,{0,Action::jump,side});
        paused.release();
        paused.advance(1./config::hz,{});
        idle.step({});
        expect(paused.now.tether.his.x == idle.now.tether.his.x);
        expect(paused.now.move.kind == Action::stride);
        expect(opposite.now.tether.his.x != idle.now.tether.his.x);
    }
    Race stored;
    stored.advance(0, {0,Action::jump});
    stored.advance(1./config::hz, {});
    expect(stored.now.move.kind == Action::jump);
    while (stored.now.move.frame + rules::buffer/2 < rules::leap.last)
        stored.step({});
    stored.step({0,Action::slide});
    for (unsigned i=0; i<rules::buffer; ++i) stored.step({});
    expect(stored.now.move.kind == Action::slide);
    Race close;
    std::array<bool, std::size(rules::turns)> seen{};
    while (close.now.finish == Finish::live) {
        close.step(journey::precision(close));
        const Pose pose(close, 1);
        for (const auto layer : {pose.gait, pose.wrap, pose.face, pose.action})
            if (layer.weight > 0)
                expect(layer.frame >= 0 && layer.frame <= config::lastFrame && layer.weight <= 1);
        if (pose.reaction == Reaction::forward) continue;
        const unsigned id = unsigned(pose.reaction);
        if (std::abs(pose.face.frame - rules::turns[id].peak) < 1) {
            expect(pose.face.weight == 1 && pose.action.weight == 0);
            if (pose.reaction == Reaction::amusement) expect(close.now.chains);
            if (pose.reaction == Reaction::exhilaration) expect(close.now.narrow);
            seen[id] = true;
        }
    }
    expect(std::ranges::all_of(seen, [](bool t) { return t; }));
    expect(close.now.hearts == rules::hearts && close.now.multiplier() == rules::tiers);
    // Each fixed tick in the anticipation interval must start a real
    // plant and reach the authored clearance interval in time. Exercise
    // the entire moving chain at its earned speed on both layouts.
    unsigned covered{};
    for (auto layout : {config::seed,seed}) {
        for (auto kind : {Action::jump,Action::slide}) {
            const bool jump = kind == Action::jump;
            const auto& clip = jump ? rules::leap : rules::duck;
            const double preparation = clip.peak - clip.first;
            const auto cue = jump ? Cue::jump : Cue::slide;
            for (unsigned early = 0; early <= rules::assist; ++early) {
                Race attempt(layout);
                bool pressed = false;
                while (attempt.now.finish == Finish::live) {
                    auto input = journey::clean(attempt,!jump,jump);
                    const auto next = attempt.now.next;
                    if (!pressed && next < rules::signals.size() && attempt.cue(next) == cue &&
                        attempt.eta(next) <= preparation+early) {
                        input.press = kind;
                        pressed = true;
                    }
                    attempt.step(input);
                    if (input.press == kind) {
                        const auto& move = attempt.now.move;
                        expect(move.kind == kind && move.frame > clip.first);
                        expect(Pose(attempt,1).action.weight>0);
                        ++covered;
                    }
                }
                expect(pressed && attempt.now.hearts == rules::hearts &&
                       attempt.now.finish == Finish::won);
            }
        }
    }
    std::cout << "Immediate plants and successful completions " << covered << '\n';
    expect(first == PARIS_GOLDEN);
}
