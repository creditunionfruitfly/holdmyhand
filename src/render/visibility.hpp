#pragma once
#include "collar.hpp"
#include <array>

namespace hmh {
struct Visibility {
    static constexpr auto frames = std::to_array<unsigned>(
        {studio::cues[0], studio::cues[1], studio::cues[2], studio::cues[3], studio::cues[4], studio::cues[5],
         studio::cues[6], studio::cues[7], config::lastFrame});
    static constexpr std::array<char, 8> code{'H', 'M', 'H', 'A', 'O', '0', '2', 0};
    Visibility(const std::filesystem::path& file, const rig::Performance& take,
               const std::filesystem::path& maskFile, const engine::render::Scene& scene);
    void apply(engine::render::Scene&, double frame, bool right) const;

  private:
    unsigned start, count;
    Collar collar;
    std::vector<unsigned char> bytes;
    std::vector<std::array<unsigned char, 2>> finish;
    struct Edge {
        unsigned id;
        float distance;
    };
    std::vector<Edge> relief;
    void nails(const rig::Performer&, bool, std::vector<float>&);
    void knuckles(const engine::render::Scene&, const rig::Performer&, bool, std::vector<float>&);
};
} // namespace hmh
