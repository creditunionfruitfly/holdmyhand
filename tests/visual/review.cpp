#include "render/review.hpp"
#include <algorithm>
#include <iostream>

using namespace hmh;
using namespace hmh::config;
using glm::vec3;

int main(int argc, char** argv) try {
    if (argc < 2) return 1;
    const bool full = argc > 2;
    for (bool paris : {false, true}) {
        Track track(false);
        Review stage(track, argv[1], paris);
        const auto& scene = track.scene;
        for (const auto& v : scene.vertices)
            if (!std::isfinite(glm::length(v.normal))) return 2;
        for (const auto i : scene.indices) if (i >= scene.vertices.size()) return 3;
        if (std::ranges::any_of(scene.nodes, [](const auto& n) { return n.name == "Capsule"; })) return 4;
        const auto& mask = scene.textures.back();
        if ((1u << (mask.levels - 1)) != mask.width) return 10;
        std::vector<vec3> previous;
        const auto tail = std::span(scene.vertices).subspan(scene.deform.firstVertex);
        for (const auto& v : tail) previous.push_back(v.position);
        stage.place(1, {}, float(width) / height);
        for (unsigned i = 0; i < tail.size(); ++i)
            if (vec3(tail[i].color) != previous[i] || tail[i].color.w < 0 || tail[i].color.w > 0xffffff)
                return 11;
        stage.stationary();
        for (const auto& v : tail)
            if (vec3(v.color) != v.position) return 12;
        for (bool right : {false, true}) {
            glm::vec2 low(1), high(0);
            const auto frames = full && !paris ? lastFrame : 0u;
            for (unsigned f = 0; f <= frames; ++f) {
                const auto camera = stage.place(f, {.right = right}, float(width) / height);
                const auto screen = camera.project(stage.grip);
                if (!screen || !screen->inside) return 5;
                low = glm::min(low, screen->uv);
                high = glm::max(high, screen->uv);
                if (f && f != shockFrame && f != panicFrame && f != leapFrame &&
                    f != slideFrame && f != joyFrame && f != smileFrame) continue;
                for (const auto view : {View::eyes, View::grip, View::palm, View::face,
                                        View::front, View::angle, View::rear, View::side}) {
                    for (const float aspect : {float(width)/height, float(height)/width}) {
                        const auto cam = stage.place(f, {.view = view, .right = right}, aspect);
                        if (!cam.valid()) return 6;
                        if (view == View::eyes || view == View::grip || view == View::palm) {
                            auto grip = cam.project(stage.grip);
                            if (!grip || !grip->inside) return 7;
                            continue;
                        }
                        if (scene.nodes[stage.take.runner.actor.node].visible) return 8;
                        if (view == View::face) continue;
                        const auto& actor = stage.take.her.actor;
                        const auto& world = scene.nodes[actor.node].world;
                        for (unsigned j = 0; j < actor.rig.vertices.size(); ++j) {
                            const auto p = scene.vertices[actor.firstVertex + j].position;
                            const auto projected = cam.project(vec3(world * glm::vec4(p, 1)));
                            if (!projected || !projected->inside) {
                                std::cerr << "crop frame=" << f << " view=" << int(view)
                                          << " aspect=" << aspect << " vertex=" << j << '\n';
                                return 9;
                            }
                        }
                    }
                }
            }
            std::cout << "paris=" << paris << " right=" << right << " grip=" << low.x << ".."
                      << high.x << ", " << low.y << ".." << high.y << '\n';
        }
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
