#pragma once
#include "lookdev.hpp"
#include "rig/performance.hpp"
#include <array>

namespace hmh {
struct Visibility {
    static constexpr auto frames = std::to_array<unsigned>(
        {studio::cues[0], studio::cues[1], studio::cues[2], studio::cues[3], studio::cues[4], studio::cues[5],
         studio::cues[6], studio::cues[7], config::lastFrame});
    static constexpr std::array<char, 8> code{'H', 'M', 'H', 'A', 'O', '0', '1', 0};
    Visibility(const std::filesystem::path& file, const rig::Performance& take);
    void apply(engine::render::Scene&, double frame, bool right) const;

  private:
    unsigned start, count;
    std::vector<unsigned char> bytes;
};
} // namespace hmh
