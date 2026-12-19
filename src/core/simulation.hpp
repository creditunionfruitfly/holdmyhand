#pragma once
#include "config.hpp"
#include "events.hpp"
#include "math.hpp"
#include <array>
#include <cstdint>

namespace hmh {
class Sfc32 {
    std::uint32_t a{}, b, c{}, counter{1};
public:
    explicit Sfc32(std::uint32_t seed);
    std::uint32_t next();
};

struct Step { std::uint64_t tick; double metres; };
struct ChunkEntered { std::uint64_t chunk; std::uint32_t variant; };

class Simulation {
    Sfc32 rng;
    double previous{}, remainder{};

public:
    explicit Simulation(std::uint32_t seed);
    EventBus<Step, ChunkEntered> events;
    Step current{};
    std::uint64_t chunk{};
    std::array<std::uint32_t, config::chunks> variants{};

    void step();
    double advance(double elapsed);
};
} // namespace hmh
