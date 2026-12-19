#include "world/track.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

int main() {
    namespace cfg = hmh::config;
    hmh::Simulation sim(cfg::seed);
    hmh::Track track;
    const auto& nodes = track.scene.nodes;
    const auto count = nodes.size();
    const auto draws = track.scene.draws.size();
    const auto capsule = std::find_if(nodes.begin(), nodes.end(), [](const auto& n) {
        return n.name == "Capsule";
    });
    if (!draws || capsule == nodes.end() || capsule->parent != int(track.rig)) return 1;
    for (unsigned tick = 0; tick < cfg::smokeTicks; ++tick) {
        const double distance = sim.advance(1. / cfg::hz);
        const float eye = track.place(sim, distance);
        const auto slot = sim.chunk % cfg::chunks;
        const float trackZ = nodes[track.sections[slot]].world[3].z;
        const float error = std::abs((eye - capsule->world[3].z) - cfg::link);
        const float tolerance = std::numeric_limits<float>::epsilon() * float(cfg::chunkMetres);
        if (count != nodes.size() || track.scene.draws.size() != draws || error > tolerance ||
            std::abs(eye - trackZ) > cfg::chunkMetres / 2 + cfg::nearClip) {
            std::cerr << "Broken track or rigid link at step " << tick << '\n';
            return 1;
        }
    }
}
