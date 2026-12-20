#pragma once
#include "guides.hpp"
#include <algorithm>
#include <bit>
#include <vector>

namespace hmh::hair {
// The scripted take is finite. Store displacements from the head transform
// as interpolating wavelets along time and length. Roots remain exact.
class Record {
  public:
    static constexpr unsigned count = cfg::guides / cfg::guideStride;
    static constexpr unsigned frames = config::lastFrame + 1;
    static constexpr unsigned block = cfg::points;
    static_assert(std::has_single_bit(block));
    using Row = std::array<glm::vec3, block + 1>;
    using Frame = std::array<Row, count>;
    static constexpr std::array<unsigned, 6> header{
        0x57484d48u, 1, frames, count, block, std::bit_cast<unsigned>(cfg::recordStep)};
    // Odd samples are predicted from their four even neighbours. Clamp
    // indices to this level, so a random seek needs no finer samples.
    static std::array<unsigned, 4> around(unsigned t, unsigned h, unsigned last) {
        const auto left = t - h;
        const auto end = last / (2 * h) * (2 * h);
        return {left >= 2 * h ? left - 2 * h : 0, left, std::min(end, t + h), std::min(end, t + 3 * h)};
    }
    static glm::vec3 cubic(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d) {
        return ((b + c) * 9.f - (a + d)) / 16.f;
    }

    explicit Record(const std::filesystem::path& path);
    std::shared_ptr<const Frame> read(unsigned t, bool right);

  private:
    struct Entry {
        unsigned key{};
        std::shared_ptr<Frame> data;
    };
    std::array<unsigned, frames * 2 + 1> offset{};
    std::vector<unsigned char> bytes;
    // One four-neighbour stencil per scale. A parent is held by its caller
    // until reconstruction finishes even across a cache replacement.
    std::array<std::array<Entry, 4>, std::bit_width(block)> cache{};
    void unpack(Frame& frame, unsigned key) const;
};
} // namespace hmh::hair
