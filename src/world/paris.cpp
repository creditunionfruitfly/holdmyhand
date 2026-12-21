#include "paris.hpp"
#include "rig/performance.hpp"
#include <engine/assets/pack.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <charconv>

namespace hmh::quay {
namespace r = engine::render;
using namespace config;

glm::mat4 pose(Crossing event, double frame, double distance) {
    const double t = (frame - event.frame) / hz;
    double z = distance - rig::course(event.frame).metres;
    double y = 0, angle = 0;
    switch (event.prop) {
    case Prop::piano: {
        const double fall = std::sqrt(2 * pivot / gravity);
        const double elapsed = std::clamp(t + leadSteps / cadence + fall, 0., fall);
        y = std::max(0., pivot - gravity * elapsed * elapsed / 2);
        break;
    }
    case Prop::barrel:
    case Prop::keg: {
        y = event.prop == Prop::barrel ? barrelRadius : kegRadius;
        const double travel = std::clamp(t * takeSpeed * rollFraction, -2. * config::link, 2. * config::link);
        angle = travel / y;
        z += travel;
        break;
    }
    case Prop::girder: {
        // Rotate the beam and lines about one immovable winch. At the crossing
        // the first beam is at its low point and the second has swung up.
        constexpr double length = pivot - lowPoint;
        const double phase = t * std::sqrt(gravity / length);
        if (event.pass) {
            const double extent = std::acos(1 - dodgeMetres / length);
            z -= length * std::sin(extent);
            angle = -extent * std::cos(phase);
        } else {
            angle = -std::asin(config::link / length) * std::sin(phase);
        }
        y = pivot - length * std::cos(angle);
        z -= length * std::sin(angle);
        break;
    }
    }
    auto local = glm::translate(glm::mat4(1), glm::vec3(event.x, y, z));
    return glm::rotate(local, float(angle), glm::vec3(1, 0, 0));
}

void Paris::load(r::Scene& scene, const std::filesystem::path& file) {
    scene = engine::assets::loadScene(file, {.validateSurface = true});
    authoredZ.clear();
    authoredY.clear();
    props.clear();
    std::array<bool, crossings.size()> found{}, lines{};
    for (unsigned i = 0; i < scene.nodes.size(); ++i) {
        const auto& node = scene.nodes[i];
        if (node.parent >= 0)
            throw std::runtime_error("Expected stage-space transforms");
        authoredZ.push_back(node.local[3].z);
        authoredY.push_back(node.local[3].y);
        const bool line = node.name.starts_with("Line-");
        if (!line && !node.name.starts_with("Pass-"))
            continue;
        unsigned j = 0;
        const auto end = node.name.data() + node.name.size();
        const auto [next, error] = std::from_chars(node.name.data() + 5, end, j);
        if (next != end || error != std::errc{} || j >= crossings.size())
            throw std::runtime_error("Unknown Paris crossing");
        auto& seen = line ? lines[j] : found[j];
        if (seen)
            throw std::runtime_error("Duplicate Paris attachment");
        seen = true;
        props.push_back({i, j});
    }
    for (unsigned i = 0; i < crossings.size(); ++i)
        if (!found[i] || lines[i] != (crossings[i].prop == Prop::girder))
            throw std::runtime_error("Incomplete Paris crossing");
    const auto dome = std::ranges::find(scene.materials, "Heavens", &r::Material::name);
    const auto map = std::ranges::find(scene.textures, "Sky radiance", &r::Texture::name);
    if (dome == scene.materials.end() || map == scene.textures.end() || map->format != r::Format::rgba16f)
        throw std::runtime_error("Missing linear sky");
    sky = int(map - scene.textures.begin());
    dome->albedo = sky;
    std::ranges::stable_sort(scene.draws, {},
                             [](const r::Draw& d) { return std::pair{d.material, d.firstIndex}; });
    scene.instanceRuns = true;
}

void Paris::place(r::Scene& scene, double frame, glm::vec2 below) const {
    const double distance = rig::course(frame).metres;
    for (unsigned i = 0; i < authoredZ.size(); ++i) {
        auto& root = scene.nodes[i].local[3];
        root.y = authoredY[i] - below.x;
        root.z = authoredZ[i] + float(distance) - below.y;
    }
    for (const auto [node, crossing] : props) {
        auto& local = scene.nodes[node].local;
        local = pose(crossings[crossing], frame, distance);
        local[3].y -= below.x;
        local[3].z -= below.y;
    }
}
} // namespace hmh::quay
