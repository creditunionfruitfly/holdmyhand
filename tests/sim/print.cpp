#include "audio/print.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <cmath>

using namespace hmh;
using namespace hmh::audio;
namespace fs = std::filesystem;

float listen(const Library& session, const Plan& plan, const Print& take, const Clock& clock,
             const fs::path& path = {}) {
    float peak = 0;
    double power = 0;
    std::vector<Stereo> score(duration);
    for (const auto& bar : clock.sequence())
        renderBar(std::span(score).subspan(bar.first, bar.end - bar.first), session, plan, bar);
    for (unsigned i = 0; i < duration; ++i) {
        // Bound any independent gain selection from silence to unity,
        // even if muting one bus removes phase cancellation.
        const auto v = take.voice[i], f = take.effects[i], s = score[i];
        peak = std::max({peak, std::abs(v.left) + std::abs(f.left) + std::abs(s.left),
                         std::abs(v.right) + std::abs(f.right) + std::abs(s.right)});
        const auto mixed = v + f + s;
        score[i] = mixed;
        power += mixed.left * mixed.left + mixed.right * mixed.right;
    }
    if (!(power > 0 && std::isfinite(power) && peak < 1))
        throw std::runtime_error("Silent or clipping take");
    if (!path.empty()) {
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<const char*>(score.data()),
                   std::streamsize(score.size() * sizeof(Stereo)));
        file.close();
        if (!file)
            throw std::runtime_error("Could not print review");
    }
    return peak;
}

int main(int argc, char** argv) try {
    if (argc < 2 || argc > 3)
        return 1;
    const fs::path root(argv[1]);
    const Library session(root / "audio");
    engine::render::Scene scene;
    rig::Performance pair(scene, root / "character");
    const auto left = pan(-1), right = pan(1), centre = pan(0);
    if (left.left != 1 || left.right != 0 || right.right != 1 || right.left != 0 ||
        centre.left != centre.right)
        return 2;
    float highest = 0;
    for (bool mirrored : {false, true}) {
        Plan plan(pair, mirrored);
        Print take(session, plan);
        if (take.voice.front().left != 0 || take.effects.front().right != 0)
            return 3;
        for (unsigned tier = 0; tier < std::size(tiers); ++tier) {
            Clock clock(tier);
            fs::path file;
            if (argc == 3 && tier == takeTier)
                file = fs::path(argv[2]) / (mirrored ? "right.f32" : "left.f32");
            highest = std::max(highest, listen(session, plan, take, clock, file));
            for (unsigned n = 0; n < std::size(tiers); ++n)
                clock.request((tier + n + 1) % std::size(tiers), clock.sequence()[n].end);
            highest = std::max(highest, listen(session, plan, take, clock));
        }
    }
    std::cout << "Peak bound over stereo prints and switches " << highest << '\n';
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 4;
}
