#include "hair/guides.hpp"
#include "lookdev.hpp"
#include <chrono>
#include <iostream>
#include <fstream>
#include <limits>

using namespace hmh;
using namespace hmh::hair;

namespace {
bool bindings(const std::filesystem::path& file, const Guides& groom) {
    // Every new root must be an actual stored barycentric position, in
    // strand order. Use independent reads and a different interpolation.
    std::ifstream in(file, std::ios::binary);
    in.exceptions(std::ios::failbit | std::ios::badbit);
    std::array<unsigned, 10> h;
    in.read(reinterpret_cast<char*>(h.data()), sizeof(h));
    std::vector<glm::vec3> positions(h[3]);
    std::vector<std::array<unsigned, 3>> triangles(h[4]);
    in.read(reinterpret_cast<char*>(positions.data()), positions.size() * sizeof(positions[0]));
    in.read(reinterpret_cast<char*>(triangles.data()), triangles.size() * sizeof(triangles[0]));
    const auto bound = in.tellg() + std::streamoff(cfg::guides * sizeof(Strand));
    in.seekg(bound);
    const auto& roots = groom.parting();
    auto next = cfg::guides;
    std::array<unsigned,4> regions{};
    for (unsigned i = 0; i < h[7] && next < roots.size(); ++i) {
        unsigned face;
        float u, v;
        in.read(reinterpret_cast<char*>(&face), sizeof(face));
        in.read(reinterpret_cast<char*>(&u), sizeof(u));
        in.read(reinterpret_cast<char*>(&v), sizeof(v));
        std::uint16_t region;
        constexpr auto adjacent = 3 * sizeof(std::uint16_t);
        in.seekg(adjacent, std::ios::cur);
        in.read(reinterpret_cast<char*>(&region), sizeof(region));
        in.seekg(h[9] - sizeof(face) - sizeof(u) - sizeof(v) - adjacent - sizeof(region), std::ios::cur);
        const auto [a,b,c] = triangles.at(face);
        const auto expected = positions.at(a)*(1-u-v) + positions.at(b)*u + positions.at(c)*v;
        if (glm::distance(expected, roots[next][0]) > cfg::epsilon) continue;
        ++regions.at(region);
        // Roots from behind the temples must straddle the gap, grow
        // outwards and leave a visible part between the two banks.
        if (region >= 2) {
            const auto x = roots[next][0].x;
            const auto width = std::abs(x) * 2;
            if (width <= studio::midSpread || width >= studio::partWidth ||
                x * (roots[next][1].x - x) <= 0) return false;
        }
        ++next;
    }
    if (next <= cfg::guides || next != roots.size()) return false;
    for (auto count : regions) if (!count) return false;
    std::cout << "temple_bindings=" << regions[0] + regions[1]
              << " part_bindings=" << regions[2] + regions[3] << '\n';
    // Reject an out-of-bounds triangle, a non-finite weight and a bad
    // guide reference even on a strand excluded from the preview.
    const std::filesystem::path bad = "invalid-binding.test";
    bool rejected = true;
    for (unsigned field : {0u, 12u, 20u}) {
        std::filesystem::copy_file(file, bad, std::filesystem::copy_options::overwrite_existing);
        {
            std::fstream bytes(bad, std::ios::in | std::ios::out | std::ios::binary);
            bytes.exceptions(std::ios::failbit | std::ios::badbit);
            const auto bits = std::numeric_limits<std::uint32_t>::max();
            bytes.seekp(bound + std::streamoff(field));
            bytes.write(reinterpret_cast<const char*>(&bits), sizeof(bits));
        }
        try {
            const Guides invalid(bad);
            rejected = false;
        } catch (const std::runtime_error&) {}
        std::filesystem::remove(bad);
    }
    return rejected;
}
}

int main(int argc, char** argv) try {
    if (argc < 2) return 1;
    const std::filesystem::path folder(argv[1]);
    const auto file = folder / "her.hair.bin";
    engine::render::Scene scene;
    rig::Performance take(scene, folder);
    const bool full = argc == 3 && std::string_view(argv[2]) == "--full";
    Guides groom(file, full ? 1 : cfg::guideStride);
    if (!bindings(file, groom)) return 7;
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
