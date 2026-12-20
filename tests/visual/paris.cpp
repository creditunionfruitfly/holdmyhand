#include "world/paris.hpp"
#include "rig/performance.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <algorithm>
#include <limits>

using namespace hmh;
using namespace hmh::quay;
using engine::render::Scene;
using glm::vec3;
namespace {
struct Box {
    vec3 lo{std::numeric_limits<float>::max()}, hi{-lo};
    void expand(vec3 p) {
        lo = glm::min(lo, p);
        hi = glm::max(hi, p);
    }
    float gap(Box b) const {
        const auto d = glm::max(b.lo - hi, lo - b.hi);
        return std::max({d.x, d.y, d.z});
    }
};

// Use actual transformed vertices. A disjoint triangle box proves clearance.
// Overlapping boxes deliberately fail even when triangles might just miss.
Box obstacle(const Scene& scene, unsigned node, int side) {
    Box box;
    for (const auto& d : scene.draws) {
        if (d.node != node)
            continue;
        for (auto j = d.firstIndex; j < d.firstIndex + d.indexCount; ++j) {
            const auto& p = scene.vertices[scene.indices[j]].position;
            if (side != 0 && p.x * side < 0)
                continue;
            box.expand(scene.nodes[node].world * glm::vec4(p, 1));
        }
    }
    if (box.lo.x > box.hi.x)
        throw std::runtime_error("Empty obstacle");
    return box;
}

float clearance(const Scene& scene, Box prop, float closest, const glm::mat4& placement) {
    for (auto i = scene.deform.firstDraw; i < scene.draws.size(); ++i) {
        const auto& d = scene.draws[i];
        // A half-turn around Y and a lateral offset preserve axial bounds.
        Box body;
        body.expand(placement * glm::vec4(d.minimum, 1));
        body.expand(placement * glm::vec4(d.maximum, 1));
        if (body.gap(prop) >= closest)
            continue;
        for (auto j = d.firstIndex; j < d.firstIndex + d.indexCount; j += 3) {
            Box tri;
            for (unsigned k = 0; k < 3; ++k)
                tri.expand(placement * glm::vec4(scene.vertices[scene.indices[j + k]].position, 1));
            closest = std::min(closest, tri.gap(prop));
        }
    }
    return closest;
}
} // namespace

int main(int argc, char** argv) try {
    if (argc < 2)
        return 1;
    const std::filesystem::path assets(argv[1]);
    Paris stage;
    Scene scene;
    stage.load(scene, assets / "stages/paris.pack");
    if (stage.sky < 0 || !scene.instanceRuns)
        return 2;
    rig::Performance pair(scene, assets / "character");
    std::array<float, crossings.size()> gaps;
    gaps.fill(config::link);
    for (bool hand : {false, true}) {
        const double stride = argc > 2 ? .5 : 1.;
        for (double frame = 0; frame <= config::lastFrame; frame += stride) {
            const auto course = rig::course(frame);
            const auto placement =
                glm::scale(glm::translate(glm::mat4(1), vec3(-course.lane, 0, 0)), vec3(-1, 1, -1));
            pair.sample(frame, hand);
            pair.publish(scene, placement);
            stage.place(scene, frame);
            scene.updateWorld();
            for (auto [node, i] : stage.props) {
                const bool cable = scene.nodes[node].name.starts_with("Line-");
                if (cable) {
                    // There is open air between the two suspension lines.
                    for (int side : {-1, 1})
                        gaps[i] = clearance(scene, obstacle(scene, node, side), gaps[i], placement);
                } else {
                    gaps[i] = clearance(scene, obstacle(scene, node, 0), gaps[i], placement);
                }
                if (!(gaps[i] > 0)) {
                    std::cerr << scene.nodes[node].name << " intersects at " << frame << " hand=" << hand
                              << '\n';
                    return 3;
                }
            }
        }
    }
    for (unsigned i = 0; i < crossings.size(); ++i) {
        auto event = crossings[i];
        if (gaps[i] == config::link)
            return 4;
        const auto crossing = pose(event, event.frame, rig::course(event.frame).metres);
        if (std::abs(crossing[3].z) > config::floorLimit)
            return 5;
        std::cout << "crossing " << i << " at " << event.frame << ", clearance " << gaps[i] << " m\n";
        if (event.prop == Prop::piano) {
            if (crossing[3].y > config::floorLimit || pose(event, 0, 0)[3].y != float(pivot))
                return 6;
        } else if (event.prop == Prop::girder) {
            const auto top = [&](double f) {
                return pose(event, f, 0) * glm::vec4(0, float(pivot - lowPoint), 0, 1);
            };
            if (glm::distance(top(event.frame), top(0)) > config::slipLimit)
                return 7;
        }
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
