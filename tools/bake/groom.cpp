#include "hair/record.hpp"
#include <cmath>
#include <iostream>
#include <fstream>

using namespace hmh;
using namespace hmh::hair;
namespace {
void pack(std::vector<unsigned char>& out, Record::Frame& f) {
    // Lift along the guide, fine to coarse, leaving both endpoints.
    for (unsigned h = 1; h < Record::block; h *= 2)
        for (unsigned j = h; j < Record::block; j += 2 * h) {
            auto [a, b, c, d] = Record::around(j, h, Record::block);
            for (auto& row : f)
                row[j] -= Record::cubic(row[a], row[b], row[c], row[d]);
        }
    auto put = [&](unsigned n) { out.push_back(static_cast<unsigned char>(n)); };
    auto extra = [&](unsigned v) {
        if (v > 65535)
            throw std::overflow_error("Groom coefficient");
        if (v < 255)
            return put(v);
        put(255);
        put(v);
        put(v >> 8);
    };
    unsigned run = 0;
    for (const auto& row : f)
        for (const auto& p : row)
            for (auto n : {p.x, p.y, p.z}) {
                const int q = int(std::round(n / cfg::recordStep));
                if (!q) {
                    ++run;
                    continue;
                }
                const unsigned v = unsigned(q < 0 ? -q * 2 - 1 : q * 2);
                put(std::min(run, 15u) * 16 + std::min(v, 15u));
                if (run >= 15)
                    extra(run - 15);
                if (v >= 15)
                    extra(v);
                run = 0;
            }
}
} // namespace
int main(int argc, char** argv) try {
    if (argc != 3)
        return 2;
    const std::filesystem::path folder(argv[1]);
    engine::render::Scene scene;
    rig::Performance take(scene, folder);
    Guides guides(folder / "her.hair.bin");
    std::array<unsigned, 2 * Record::frames + 1> offsets{};
    std::vector<unsigned char> bytes;
    for (bool right : {false, true}) {
        std::vector<Record::Frame> clip(Record::frames);
        for (unsigned t = 0; t < clip.size(); ++t) {
            guides.seek(take, t, right);
            for (unsigned i = 0; i < guides.size(); ++i) {
                auto& row = clip[t][i];
                for (unsigned j = 0; j < cfg::points; ++j)
                    row[j] = guides.point(i, j) - glm::vec3(guides.scalp() * glm::vec4(guides.rest(i)[j], 1));
                row.back() = row[cfg::points - 1];
            }
        }
        for (unsigned h = 1; h < Record::block; h *= 2)
            for (unsigned t = h; t < Record::frames; t += 2 * h) {
                const auto [a, b, c, d] = Record::around(t, h, Record::frames - 1);
                for (unsigned i = 0; i < Record::count; ++i)
                    for (unsigned j = 0; j <= Record::block; ++j)
                        clip[t][i][j] -=
                            Record::cubic(clip[a][i][j], clip[b][i][j], clip[c][i][j], clip[d][i][j]);
            }
        for (unsigned t = 0; t < clip.size(); ++t) {
            pack(bytes, clip[t]);
            offsets[t + 1 + (right ? Record::frames : 0)] = unsigned(bytes.size());
        }
        std::cout << "right=" << right << " bytes=" << bytes.size() << std::endl;
    }
    std::ofstream out(argv[2], std::ios::binary);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    out.write(reinterpret_cast<const char*>(Record::header.data()), sizeof(Record::header));
    out.write(reinterpret_cast<const char*>(offsets.data()), sizeof(offsets));
    out.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    out.close();
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
