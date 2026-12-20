#include "hair/guides.hpp"
#include "render/gi/bvh.hpp"
#include <cmath>
#include <iostream>

using namespace hmh;

namespace {
// Trace each whole chord, including fast-moving tips. Testing only its two
// endpoints misses entry and exit through the fold of a bent knee.
bool clear(const gi::Bvh& surface, const hair::Guides& guides, unsigned frame, bool right) {
    for (unsigned i = 0; i < guides.size(); ++i) {
        auto a = guides.point(i, 0);
        for (unsigned j = 1; j < hair::cfg::points; ++j) {
            const auto b = guides.point(i, j);
            const float length = glm::distance(a, b);
            if (!(length > 0) || surface.blocked(a, (b - a) / length, length)) {
                std::cerr << (right ? "right" : "left") << " frame " << frame
                          << " guide " << i << " segment " << j << " count " << guides.size() << '\n';
                return false;
            }
            a = b;
        }
    }
    return true;
}

gi::Bvh trousers(const engine::render::Scene& scene, const rig::Performance& take) {
    const auto& her = take.her.actor;
    auto p = [&](unsigned k) { return scene.vertices.at(scene.indices.at(k)).position; };
    std::vector<gi::Triangle> triangles;
    for (unsigned i = her.firstDraw; i < her.firstDraw + her.drawCount; ++i) {
        const auto& draw = scene.draws[i];
        if (scene.materials[draw.material].name != "Twill") continue;
        for (unsigned j = draw.firstIndex; j < draw.firstIndex + draw.indexCount; j += 3)
            triangles.push_back({p(j), p(j + 1), p(j + 2)});
    }
    if (triangles.empty()) throw std::runtime_error("Missing animated trouser surface");
    return gi::Bvh(std::move(triangles));
}
} // namespace

int main(int argc, char** argv) try {
    using namespace hmh::config;
    const bool full = argc == 3 && std::string_view(argv[2]) == "--full";
    if (argc != 2 && !full) return 2;
    engine::render::Scene scene;
    const std::filesystem::path folder(argv[1]);
    rig::Performance take(scene, folder);
    const auto source = folder / "her.hair.bin";
    hair::Guides clip(source), guides(source, 1);
    clip.load(folder / "sway.pack");
    const auto step = unsigned(std::ceil(double(hz) / cadence));
    unsigned count = 0;
    for (bool right : {false, true}) {
        for (unsigned frame = 0; frame <= lastFrame; ++frame) {
            // In CI, check the airborne pose and the step into the slide.
            if (!full && frame != leapFrame && (frame + step < slideFrame || frame > slideFrame))
                continue;
            clip.seek(take, frame, right);
            take.publish(scene, glm::mat4(1));
            const auto tree = trousers(scene, take);
            if (!clear(tree, clip, frame, right)) return 1;
            if (full) {
                guides.seek(take, frame, right);
                if (!clear(tree, guides, frame, right)) return 1;
            }
            ++count;
        }
    }
    std::cout << count << " poses clear, " << clip.size() << " playback guides and "
              << (full ? guides.size() : 0) << " full-density guides per pose\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
