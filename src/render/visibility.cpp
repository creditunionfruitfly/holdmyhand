#include "visibility.hpp"
#include <algorithm>
#include <fstream>
#include <span>

namespace hmh {
Visibility::Visibility(const std::filesystem::path& file, const rig::Performance& take)
    : start(take.her.actor.firstVertex),
      count(unsigned(take.her.actor.rig.vertices.size() + take.runner.actor.rig.vertices.size())) {
    const auto expected = 2 * frames.size() * count;
    std::ifstream input(file, std::ios::binary | std::ios::ate);
    if (!input || std::size_t(input.tellg()) != code.size() + expected)
        throw std::runtime_error("Missing or incomplete character visibility");
    input.seekg(0);
    std::array<char, code.size()> header{};
    bytes.resize(expected);
    if (!input.read(header.data(), header.size()) || header != code ||
        !input.read(reinterpret_cast<char*>(bytes.data()), expected))
        throw std::runtime_error("Invalid character visibility header");
}

void Visibility::apply(engine::render::Scene& scene, double frame, bool right) const {
    frame = std::clamp(frame, 0., double(frames.back()));
    const auto index = std::lower_bound(frames.begin() + 1, frames.end(), frame) - frames.begin();
    const float t = float((frame - frames[index - 1]) / (frames[index] - frames[index - 1]));
    const auto* a = bytes.data() + count * ((right ? frames.size() : 0) + index - 1);
    const auto* b = a + count;
    auto actors = std::span(scene.vertices).subspan(start, count);
    for (unsigned i = 0; i < count; ++i) {
        auto& v = actors[i];
        // Preserve the iris and sclera colours and the previous XYZ position.
        // White vertices have a free RGB triplet for scalar cosine visibility.
        if (v.color.w == 0xffffff)
            v.color.w = float(unsigned(std::round(a[i] + (b[i] - a[i]) * t)) * 0x010101u);
    }
}
} // namespace hmh
