#pragma once
#include "world/track.hpp"
#include <engine/device/pipeline.hpp>

namespace hmh {
class Player {
    Track track;
    Simulation run;
    engine::gpu::Pipeline pipeline;
    unsigned width, height;

public:
    Player(const engine::gpu::Config& device, std::uint32_t seed);
    void frame(double seconds, unsigned w, unsigned h);
    const Step& state() const { return run.current; }
    std::string adapter() const { return pipeline.adapter(); }
    bool tracing() const { return pipeline.tracing(); }
};
} // namespace hmh
