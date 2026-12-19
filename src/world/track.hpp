#pragma once
#include "core/simulation.hpp"
#include <engine/render/scene.hpp>

namespace hmh {
struct Track {
    engine::render::Scene scene;
    std::array<unsigned, config::chunks> sections{}, markers{};
    unsigned rig{};

    Track();
    float place(const Simulation& run, double distance);
};
} // namespace hmh
