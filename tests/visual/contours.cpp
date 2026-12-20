#include "render/contours.hpp"
#include "rig/performance.hpp"
#include "lookdev.hpp"
#include <algorithm>
#include <iostream>
#include <span>
#include <stdexcept>

using namespace hmh;
using namespace engine::render;
using glm::vec3;

namespace {
float error95(const Scene& scene, const Draw& draw) {
    std::vector<float> error;
    error.reserve(draw.indexCount);
    for (unsigned t = draw.firstIndex; t < draw.firstIndex + draw.indexCount; t += 3)
        for (int j = 0; j < 3; ++j) {
            const auto& a = scene.vertices.at(scene.indices.at(t + j));
            const auto& b = scene.vertices.at(scene.indices.at(t + (j + 1) % 3));
            const vec3 delta = (b.position - a.position) / 3.f;
            const vec3 c1 = a.position + delta - a.normal * glm::dot(delta, a.normal);
            const vec3 c2 = b.position - delta + b.normal * glm::dot(delta, b.normal);
            const vec3 midpoint = (a.position + 3.f * (c1 + c2) + b.position) / 8.f;
            const float gap = glm::distance(midpoint, (a.position + b.position) * .5f);
            if (!std::isfinite(gap))
                throw std::runtime_error("Non-finite edge");
            error.push_back(gap);
        }
    auto p = error.begin() + error.size() * 95 / 100;
    std::nth_element(error.begin(), p, error.end());
    return *p;
}
bool patch() {
    Scene scene;
    scene.materials.push_back({.name = "portrait"});
    scene.draws.push_back({0, 0, 0, 6, {}, {}});
    scene.deform.firstDraw = 0;
    scene.indices = {0, 1, 2, 2, 3, 0};
    for (auto xy : {glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 1), glm::vec2(0, 1)}) {
        const vec3 normal = glm::normalize(vec3(xy - glm::vec2(.5f), 1));
        scene.vertices.push_back({{xy, 0}, normal, xy, {1, 0, 0, 1}, {0, 0, 0, xy.x * 0xffffff}});
    }
    Contours contour(scene);
    const auto& draw = scene.draws.front();
    std::vector<unsigned> centre;
    double area = 0;
    for (unsigned i = draw.firstIndex; i < draw.firstIndex + draw.indexCount; i += 3) {
        glm::vec2 uv[3];
        for (int j = 0; j < 3; ++j) {
            const auto id = scene.indices.at(i + j);
            const auto& v = scene.vertices.at(id);
            uv[j] = v.uv;
            if (v.uv == glm::vec2(.5f)) {
                if (v.position.z <= 0 || v.color.w != 0x808080)
                    return false;
                centre.push_back(id);
            }
        }
        const auto a = uv[1] - uv[0], b = uv[2] - uv[0];
        const float determinant = a.x * b.y - a.y * b.x;
        if (!(determinant > 0))
            return false;
        area += determinant * .5;
    }
    return area == 1 && centre.size() > 1 &&
           std::ranges::all_of(centre, [&](unsigned i) { return i == centre[0]; });
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2 || !patch())
        return 1;
    Scene scene;
    rig::Performance take(scene, argv[1]);
    const auto original = scene.draws;
    Contours contours(scene);
    std::cout << "New edge points " << contours.size() << '\n';
    constexpr float pixel = float(config::link) * studio::gate / (studio::faceLens * config::width);
    const auto topology = scene.indices;
    for (bool right : {false, true})
        for (auto frame : studio::cues) {
            take.sample(frame, right);
            take.publish(scene, glm::mat4(1), true);
            contours.update(scene);
            if (topology != scene.indices)
                return 2;
            bool face = false, enamel = false;
            for (unsigned i = 0; i < scene.draws.size(); ++i) {
                const auto& draw = scene.draws[i];
                const auto& name = scene.materials[draw.material].name;
                if (name != "portrait" && name != "Enamel") {
                    if (draw.firstIndex != original[i].firstIndex ||
                        draw.indexCount != original[i].indexCount)
                        return 3;
                    continue;
                }
                face |= name == "portrait";
                enamel |= name == "Enamel";
                float before = error95(scene, original[i]), after = error95(scene, draw);
                std::cout << frame << " " << name << " 95th percentile (mm) " << before * 1000 << " to "
                          << after * 1000 << '\n';
                if (!(after < before && after < pixel * .5f))
                    return 4;
            }
            if (!face || !enamel)
                return 5;
        }
}
