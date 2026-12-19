#include "simulation.hpp"
#include <algorithm>
#include <bit>

namespace hmh {
using namespace config;

// PractRand sfc32, with the upper word of the 64-bit seed set to zero.
Sfc32::Sfc32(std::uint32_t seed) : b(seed) {
    for (unsigned i = 0; i < warmup; ++i) next();
}
std::uint32_t Sfc32::next() {
    const auto result = a + b + counter++;
    a = b ^ (b >> shiftRight);
    b = c + (c << shiftLeft);
    c = std::rotl(c, rotation) + result;
    return result;
}

Simulation::Simulation(std::uint32_t seed) : rng(seed) {
    for (auto& variant : variants) variant = rng.next();
}

void Simulation::step() {
    previous = current.metres;
    ++current.tick;
    current.metres = double(current.tick) * speed / hz;
    while (current.metres >= double(chunk + 1) * chunkMetres) {
        variants[chunk % chunks] = rng.next();
        ++chunk;
        events.emit(ChunkEntered{chunk, variants[chunk % chunks]});
    }
    events.emit(current);
}

double Simulation::advance(double elapsed) {
    // Accumulate in fractional ticks, so a clamped frame is exactly 15 steps.
    remainder += std::clamp(elapsed, 0., maxFrame) * hz;
    while (remainder >= 1) {
        step();
        remainder -= 1;
    }
    return interpolate(previous, current.metres, remainder);
}
} // namespace hmh
