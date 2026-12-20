#include "render/gi/bvh.hpp"
#include "render/visibility.hpp"
#include "groom.hpp"
#include "transport-config.hpp"
#include <cmath>
#include <fstream>
#include <iostream>
#include <numbers>
#include <chrono>
#include <algorithm>

namespace {
using namespace hmh;
using namespace hmh::gi;
using namespace engine::render;
using glm::vec3;
namespace cfg = hmh::hair::cfg;

// One deterministic equal-area pattern shared by all vertices and samples.
// A complete sphere avoids a tangent-frame discontinuity near a pole.
auto directions() {
    std::array<vec3, 2 * transport::paths> table{};
    for (unsigned i = 0; i < table.size(); ++i) {
        const double y = 1 - 2 * (i + .5) / table.size();
        const double r = std::sqrt(1 - y * y);
        const double angle = std::numbers::pi * (3 - std::sqrt(5.)) * i;
        table[i] = vec3(r * std::cos(angle), y, r * std::sin(angle));
    }
    return table;
}

void sample(std::ostream& out, const Scene& scene) {
    static const auto rays = directions();
    std::vector<Triangle> triangles;
    triangles.reserve(scene.indices.size() / 3);
    auto point = [&](unsigned i) { return scene.vertices[scene.indices[i]].position; };
    for (unsigned j = 0; j < scene.indices.size(); j += 3)
        triangles.push_back({point(j), point(j + 1), point(j + 2)});
    const Bvh tree(std::move(triangles));
    // Restrict each sample to the fitted palm radius. Offset by the measured
    // positional stability bound, small enough to retain submillimetre gaps.
    const float radius = cfg::palm;
    std::vector<float> values(scene.vertices.size());
    for (unsigned j = 0; j < scene.vertices.size(); ++j) {
        const auto& v = scene.vertices[j];
        const vec3 origin = v.position + v.normal * float(config::slipLimit);
        float visible = 0, total = 0;
        for (const auto d : rays) {
            const float w = glm::dot(v.normal, d);
            if (w <= 0)
                continue;
            const auto hit = tree.intersect(origin, d, radius);
            visible += w * glm::smoothstep(0.f, radius, hit.t);
            total += w;
        }
        if (!(total > 0))
            throw std::runtime_error("Invalid vertex normal");
        values[j] = visible / total;
    }
    for (const float x : values)
        out.put(static_cast<char>(std::lround(x * 255)));
}
// Integrate the projected sky and ground over one head diameter. Include the
// shoulder and folded collar. Ignore the groom, which is evaluated live.
void collarSample(std::ostream& out, const Scene& scene, const rig::Performance& take, const auto& points) {
    static const auto rays = directions();
    const auto& her = take.her.actor;
    std::vector<Triangle> triangles;
    auto point = [&](unsigned i) { return scene.vertices[scene.indices[i]].position; };
    for (unsigned i = her.firstDraw; i < her.firstDraw + her.drawCount; ++i) {
        const auto& draw = scene.draws[i];
        const auto& material = scene.materials[draw.material].name;
        if (material != "portrait" && !material.starts_with("Poplin"))
            continue;
        for (unsigned j = draw.firstIndex; j < draw.firstIndex + draw.indexCount; j += 3)
            triangles.push_back({point(j), point(j + 1), point(j + 2)});
    }
    const Bvh tree(std::move(triangles));
    const float radius = 2 * cfg::colliders[0].radius;
    for (auto receiver : points) {
        const auto& v = scene.vertices[her.firstVertex + receiver.id];
        const auto origin = v.position + v.normal * float(config::slipLimit);
        float visible = 0, total = 0;
        for (const auto d : rays) {
            const float light = std::max(d.y, -d.y * studio::floorRatio);
            const float w = glm::dot(v.normal, d) * light;
            if (w <= 0)
                continue;
            const auto hit = tree.intersect(origin, d, radius);
            visible += w * glm::smoothstep(0.f, radius, hit.t);
            total += w;
        }
        // The shader decodes diffuse visibility with a square root.
        float t = total > 0 ? visible / total : 1;
        out.put(static_cast<char>(std::lround(t * t * 255)));
    }
}
} // namespace
int main(int argc, char** argv) try {
    if (argc != 3)
        return 2;
    Scene scene;
    rig::Performance take(scene, argv[1]);
    const Collar collar(scene, take);
    std::ofstream out(argv[2], std::ios::binary);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.write(Visibility::code.data(), Visibility::code.size());
    for (bool right : {false, true})
        for (unsigned frame : Visibility::frames) {
            const auto start = std::chrono::steady_clock::now();
            take.sample(frame, right);
            take.publish(scene, glm::mat4(1));
            sample(out, scene);
            out.flush();
            const auto elapsed = std::chrono::steady_clock::now() - start;
            std::cout << "take=" << right << " frame=" << frame << " size=" << out.tellp()
                      << " seconds=" << std::chrono::duration<double>(elapsed).count() << std::endl;
        }
    for (bool right : {false, true}) {
        for (unsigned k = 0; k < Collar::samples; ++k) {
            take.sample(Collar::tick(k), right);
            take.publish(scene, glm::mat4(1));
            collarSample(out, scene, take, collar.points);
        }
        std::cout << "collar=" << right << " samples=" << Collar::samples
                  << " receivers=" << collar.points.size() << " size=" << out.tellp() << std::endl;
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
