#include "hair/guides.hpp"
#include <chrono>
#include <iostream>

using namespace hmh;
using namespace hmh::hair;

int main(int argc, char** argv) try {
    if (argc < 2) return 1;
    const std::filesystem::path folder(argv[1]);
    const auto file = folder / "her.hair.bin";
    engine::render::Scene scene;
    rig::Performance take(scene, folder);
    const bool full = argc == 3 && std::string_view(argv[2]) == "--full";
    Guides groom(file, full ? 1 : cfg::guideStride);
    const auto& actor = take.her.actor.rig;
    const auto head = actor.bone("head");
    glm::mat4 bind(1);
    for (const auto& b : actor.bindings) if (int(b.bone) == head) bind = b.inverseBind;
    const auto last = full ? config::lastFrame : config::shockFrame;
    float stretch = 0, attachment = 0, motion = 0;
    std::vector<glm::vec3> tips(groom.size());
    float peak = 0;
    const auto start = std::chrono::steady_clock::now();
    for (unsigned frame = 0; frame <= last; ++frame) {
        groom.seek(take, frame, false);
        const auto m = take.her.player.joints()[head] * bind;
        for (unsigned i = 0; i < groom.size(); ++i) {
            const auto& rest = groom.rest(i);
            const auto actual = [&](unsigned j) { return groom.point(i, j); };
            const auto rigid = [&](unsigned j) { return glm::vec3(m * glm::vec4(rest[j], 1)); };
            attachment = std::max(attachment, glm::distance(actual(0), rigid(0)));
            motion = std::max(motion, glm::distance(actual(cfg::points - 1), rigid(cfg::points - 1)));
            const auto tip = actual(cfg::points - 1);
            if (frame) peak = std::max(peak, glm::distance(tip, tips[i]));
            tips[i] = tip;
            for (unsigned k = 1; k < cfg::points; ++k) {
                const float err = std::abs(glm::distance(actual(k), actual(k - 1)) -
                                           glm::distance(rest[k], rest[k - 1]));
                if (!std::isfinite(err)) return 2;
                stretch = std::max(stretch, err);
            }
        }
    }
    const auto elapsed = std::chrono::steady_clock::now() - start;
    std::cout << "guides=" << groom.size() << " frames=" << last + 1 << " root=" << attachment
              << " tip_mps=" << peak * config::hz << " stretch=" << stretch << " tip=" << motion << " measured_ms_per_step="
              << std::chrono::duration<double, std::milli>(elapsed).count() / (last + 1) << '\n';
    if (attachment > cfg::epsilon || stretch > cfg::epsilon || motion <= cfg::epsilon) return 3;
    if (peak * config::hz > cfg::speedCap) return 6;
    groom.seek(take, 0, true);
    const auto sample = groom.point(0, cfg::points - 1);
    groom.seek(take, 1, true);
    const auto next = groom.point(0, cfg::points - 1);
    groom.seek(take, .5, true);
    if (glm::distance(groom.point(0, cfg::points - 1), (sample + next) * .5f) > cfg::epsilon) return 4;
    groom.seek(take, 0, true);
    if (groom.point(0, cfg::points - 1) != sample) return 5;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
