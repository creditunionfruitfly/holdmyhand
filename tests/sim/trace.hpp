#pragma once
#include "run/race.hpp"
#include <bit>

namespace journey {
using namespace hmh;
using namespace hmh::run;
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
} // namespace journey
