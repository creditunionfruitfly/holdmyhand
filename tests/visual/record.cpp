#include "hair/record.hpp"
#include <iostream>
#include <fstream>
#include <cmath>

using namespace hmh;
using namespace hmh::hair;
int main(int argc, char** argv) try {
    if (argc < 2)
        return 1;
    const bool full = argc > 2;
    const std::filesystem::path folder(argv[1]);
    engine::render::Scene scene;
    rig::Performance take(scene, folder);
    const auto file = folder / "her.hair.bin";
    Guides solver(file), clip(file);
    clip.load(folder / "sway.pack");
    float worst = 0, stretch = 0;
    const auto limit = full ? config::lastFrame : cfg::settle;
    for (bool right : {false, true}) {
        for (unsigned frame = 0; frame <= limit; ++frame) {
            solver.seek(take, frame, right);
            clip.seek(take, frame, right);
            for (unsigned i = 0; i < solver.size(); ++i) {
                const auto& rest = solver.rest(i);
                if (glm::distance(solver.point(i, 0), clip.point(i, 0)) > cfg::epsilon)
                    return 2;
                for (unsigned j = 1; j < cfg::points; ++j) {
                    const auto p = clip.point(i, j);
                    const float d = glm::distance(p, solver.point(i, j));
                    if (!std::isfinite(d))
                        return 3;
                    worst = std::max(worst, d);
                    stretch = std::max(stretch, std::abs(glm::distance(p, clip.point(i, j - 1)) -
                                                         glm::distance(rest[j], rest[j - 1])));
                }
            }
        }
        const double key = config::panicFrame + .5;
        clip.seek(take, key, right);
        const auto tip = clip.point(0, cfg::points - 1);
        clip.seek(take, config::lastFrame, !right);
        clip.seek(take, key, right);
        if (clip.point(0, cfg::points - 1) != tip)
            return 4;
    }
    std::cout << "peak_m=" << worst << " stretch_m=" << stretch << '\n';
    if (worst > cfg::correctionCap || stretch > cfg::epsilon)
        return 5;
    const std::filesystem::path bad = "short-motion.test";
    std::ofstream(bad, std::ios::binary).put(0);
    bool rejected = false;
    try {
        clip.load(bad);
    } catch (const std::exception&) {
        rejected = true;
    }
    std::filesystem::remove(bad);
    if (!rejected)
        return 6;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
