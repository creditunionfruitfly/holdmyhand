#include "world/paris.hpp"
#include "render/gi/trace.hpp"
#include "config.hpp"
#include <cmath>
#include <iostream>
#include <string_view>
#include <stdexcept>

using namespace hmh;
using namespace hmh::quay;

int main(int argc, char** argv) try {
    if (argc != 2)
        return 1;
    engine::render::Scene scene;
    Paris stage;
    stage.load(scene, argv[1]);
    unsigned checked = 0;
    for (auto [node, event] : stage.props) {
        const auto& item = crossings[event];
        if (item.prop != Prop::piano)
            continue;
        // Isolate the moving mesh in its own coordinate system.
        std::vector<gi::Triangle> shell;
        for (const auto& d : scene.draws) {
            if (d.node != node)
                continue;
            auto p = [&](unsigned i) { return scene.vertices[scene.indices[d.firstIndex + i]].position; };
            for (unsigned i = 0; i < d.indexCount; i += 3)
                shell.push_back({p(i), p(i + 1), p(i + 2)});
        }
        const gi::Bvh mesh(std::move(shell));
        constexpr float pitch = keybed / whiteKeys;
        constexpr float distance = config::link + float(config::takeSpeed * leadSteps / config::cadence);
        auto visible = [&](gi::vec3 key) {
            // Eye level at touchdown. Sweep the camera parallel to the rack
            // so that an end block cannot obscure a key on the far side.
            gi::vec3 eye{key.x, config::eyeHeight, distance};
            const auto hit = mesh.intersect(eye, glm::normalize(key - eye));
            if (!hit || std::abs(hit.t - glm::distance(eye, key)) > gi::transport::offset) {
                std::cerr << scene.nodes[node].name << " obscured at x=" << key.x << " y=" << key.y << '\n';
                throw std::runtime_error("Check the fallboard and rack.");
            }
        };
        unsigned raised = 0;
        constexpr std::string_view octave = "ABCDEFG";
        for (unsigned i = 0; i < whiteKeys; ++i) {
            const float x = (i + .5f) * pitch - keybed * .5f;
            visible({x, naturalHeight, naturalDepth});
            const char note = octave[i % octave.size()];
            if (note != 'B' && note != 'E' && i + 1 < whiteKeys) {
                visible({x + pitch * .5f, accidentalHeight, accidentalDepth});
                ++raised;
            }
        }
        if (raised != blackKeys)
            return 2;
        checked += whiteKeys + raised;
    }
    std::cout << checked << " key sight lines clear\n";
    return checked ? 0 : 3;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 4;
}
