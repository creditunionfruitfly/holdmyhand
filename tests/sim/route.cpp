#include "core/simulation.hpp"
#include <bit>
#include <iostream>
#include <limits>

using namespace hmh;
using namespace hmh::config;

int main() {
    Simulation a(seed), b(seed), other(seed ^ 1);
    if (a.variants == other.variants) return 1;
    std::uint64_t steps{}, entries{};
    a.events.on<Step>([&](const Step& e) { steps = e.tick; });
    a.events.on<ChunkEntered>([&](const ChunkEntered& e) {
        if (e.chunk == entries + 1 && e.variant == a.variants[e.chunk % chunks]) ++entries;
    });

    // FNV-1a over explicit little-endian words. Never hash padding or formatted decimals.
    std::uint32_t hash = offsetBasis;
    auto mix = [&]<class T>(T word) {
        for (std::size_t i = 0; i < sizeof(T); ++i) {
            hash = (hash ^ std::uint8_t(word)) * prime;
            word >>= std::numeric_limits<std::uint8_t>::digits;
        }
    };
    for (unsigned i = 0; i < smokeTicks; ++i) {
        a.step();
        b.advance(1. / hz);
        if (a.current.tick != b.current.tick || a.current.metres != b.current.metres ||
            a.chunk != b.chunk || a.variants != b.variants || steps != i + 1 || entries != a.chunk) {
            std::cerr << "Replay diverged at step " << i + 1 << '\n';
            return 1;
        }
        mix(a.current.tick);
        mix(std::bit_cast<std::uint64_t>(a.current.metres));
        mix(a.chunk);
        mix(a.variants[a.chunk % chunks]);
    }
    std::cout << "route=" << std::hex << hash << std::dec << " ticks=" << steps
              << " metres=" << a.current.metres << '\n';
    if (!entries || hash != EXPECTED_ROUTE) return 1;

    Simulation paced(seed);
    if (paced.advance(-1) != 0 || paced.advance(.5 / hz) != 0 || paced.current.tick) return 1;
    if (paced.advance(1. / hz) != (speed / hz) / 2 || paced.current.tick != 1) return 1;
    paced.advance(maxFrame * 2);
    return paced.current.tick == 1 + hz * maxFrame ? 0 : 1;
}
