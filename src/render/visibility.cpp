#include "visibility.hpp"
#include <algorithm>
#include <fstream>
#include <span>

namespace hmh {
Visibility::Visibility(const std::filesystem::path& file, const rig::Performance& take,
                       const std::filesystem::path& maskFile, const engine::render::Scene& scene)
    : start(take.her.actor.firstVertex),
      count(unsigned(take.her.actor.rig.vertices.size() + take.runner.actor.rig.vertices.size())),
      collar(scene, take) {
    const auto expected = 2 * frames.size() * count;
    std::ifstream input(file, std::ios::binary | std::ios::ate);
    if (!input || std::size_t(input.tellg()) != code.size() + expected + collar.size())
        throw std::runtime_error("Missing or incomplete character visibility");
    input.seekg(0);
    std::array<char, code.size()> header{};
    bytes.resize(expected);
    if (!input.read(header.data(), header.size()) || header != code ||
        !input.read(reinterpret_cast<char*>(bytes.data()), expected) ||
        !input.read(reinterpret_cast<char*>(collar.bytes.data()), collar.size()))
        throw std::runtime_error("Invalid character visibility header");

    // HMHMSK01 stores two UNORM8 values per rig vertex and a SHA-256
    // trailer. character:check validates the digest against both source rigs.
    std::ifstream masks(maskFile, std::ios::binary | std::ios::ate);
    const std::size_t payload = count * sizeof(finish.front());
    if (!masks || std::size_t(masks.tellg()) != header.size() + payload + 32)
        throw std::runtime_error("Missing or incomplete hand masks");
    finish.resize(count);
    masks.seekg(0);
    if (!masks.read(header.data(), header.size()) ||
        std::string_view(header.data(), header.size()) != "HMHMSK01" ||
        !masks.read(reinterpret_cast<char*>(finish.data()), payload))
        throw std::runtime_error("Invalid hand mask header");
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
        // R is visibility, G is the nail plate, B is the palmar surface.
        if (v.color.w == 0xffffff) {
            const unsigned occlusion = unsigned(double(a[i] + (b[i] - a[i]) * t) + .5);
            v.color.w = float(occlusion | (finish[i][0] << 8) | (finish[i][1] << 16));
        }
    }
    collar.apply(actors, frame, right);
}
} // namespace hmh
