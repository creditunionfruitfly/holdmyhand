#include "weave.hpp"
#include "lookdev.hpp"
#include "config.hpp"
#include "core/simulation.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <numbers>
#include <stdexcept>

namespace hmh {
using namespace engine::render;
using namespace studio::yarn;
namespace {
constexpr unsigned width = yarns * texels;
static_assert(std::has_single_bit(width));

// Periodic plain weave with individually dyed warp and weft. Average
// linear pigment and signed slopes separately when reducing the tile.
Texture loom() {
    Texture texture{"Shirting", width, width, 1, Format::rgba8, {}};
    auto& bytes = texture.bytes;
    Sfc32 rng(config::seed);
    const auto dye = [&]() { return float(rng.next()) * (2.f / float(UINT32_MAX)) - 1.f; };
    constexpr float pi = std::numbers::pi_v<float>;
    std::array<float, yarns> warp{}, weft{};
    for (auto& tone : warp)
        tone = dye();
    for (auto& tone : weft)
        tone = dye();
    std::vector<float> height(width * width), colour(width * width);
    for (unsigned y = 0; y < width; ++y)
        for (unsigned x = 0; x < width; ++x) {
            float u = (x + .5f) / texels, v = (y + .5f) / texels;
            const float a = std::sin(pi * u), b = std::sin(pi * v);
            const float onTop = .5f + .5f * a * b;
            const float top = glm::mix(a * a, b * b, onTop);
            const auto i = x + y * width;
            const auto pigment = glm::mix(warp[x / texels], weft[y / texels], onTop);
            height[i] = top + roughness * dye();
            colour[i] = (pigment + roughness * (top - .5f) + roughness * roughness * dye()) * .5f;
        }
    auto channel = [&](float value) {
        bytes.push_back(std::uint8_t(std::clamp(value * .5f + .5f, 0.f, 1.f) * 255 + .5f));
    };
    bytes.reserve(width * width * 4 * 4 / 3);
    auto at = [&](unsigned x, unsigned y) { return height[x % width + (y % width) * width]; };
    for (unsigned y = 0; y < width; ++y)
        for (unsigned x = 0; x < width; ++x) {
            channel(colour[x + y * width]);
            channel((at(x + 1, y) - at(x - 1, y)) * .5f);
            channel((at(x, y + 1) - at(x, y - 1)) * .5f);
            bytes.push_back(255);
        }
    unsigned offset = 0;
    for (unsigned n = width; n > 1; n /= 2) {
        const auto next = unsigned(bytes.size());
        for (unsigned y = 0; y < n; y += 2)
            for (unsigned x = 0; x < n; x += 2)
                for (unsigned k = 0; k < 4; ++k) {
                    const auto i = offset + (x + y * n) * 4 + k;
                    unsigned sum = bytes[i] + bytes[i + 4] + bytes[i + 4 * n] + bytes[i + 4 * n + 4];
                    bytes.push_back(std::uint8_t((sum + 2) / 4));
                }
        ++texture.levels;
        offset = next;
    }
    return texture;
}
} // namespace

Weave::Weave(Scene& scene) {
    const int slot = int(scene.textures.size());
    scene.textures.push_back(loom());
    const auto start = scene.deform.firstVertex;
    std::vector<std::array<unsigned, 3>> used(scene.vertices.size() - start);
    for (unsigned d = scene.deform.firstDraw; d < scene.draws.size(); ++d) {
        const auto& draw = scene.draws[d];
        auto& mat = scene.materials[draw.material];
        const bool cuff = mat.name.starts_with("Runner") && mat.name.contains("chambray");
        const bool shirt = mat.name.starts_with("Runner") && mat.name.contains("indigo");
        if (!cuff && !shirt && !mat.name.starts_with("Poplin"))
            continue;
        if (mat.albedo >= 0 && mat.albedo != slot)
            throw std::runtime_error("Shirting already has an image");
        mat.albedo = slot;
        const float repeat = (cuff ? chambray : poplin) / yarns;
        for (unsigned j = draw.firstIndex; j < draw.firstIndex + draw.indexCount; j += 3) {
            auto* triangle = scene.indices.data() + j;
            auto p = [&](unsigned k) { return scene.vertices[triangle[k]].position; };
            const auto n = glm::abs(glm::cross(p(1) - p(0), p(2) - p(0)));
            // Project along the dominant face axis. The retained area
            // is at least 1/sqrt(3) of the source for every triangle.
            const unsigned axis = n.x >= n.y && n.x >= n.z ? 0 : n.y >= n.z ? 1 : 2;
            for (unsigned k = 0; k < 3; ++k) {
                const auto source = triangle[k];
                auto& record = used.at(source - start);
                if (!record[axis]) {
                    auto point = p(k);
                    unsigned id = source;
                    if (record[0] || record[1] || record[2]) {
                        id = unsigned(scene.vertices.size());
                        auto copy = scene.vertices[source];
                        scene.vertices.push_back(copy);
                    }
                    const auto uv = glm::vec2(point[(axis + 1) % 3], point[(axis + 2) % 3]) * repeat;
                    points.push_back({source, id, uv});
                    record[axis] = id + 1;
                }
                triangle[k] = record[axis] - 1;
            }
        }
    }
    update(scene);
}

void Weave::update(Scene& scene) const {
    for (const auto& point : points) {
        auto& v = scene.vertices[point.id];
        if (point.source != point.id)
            v = scene.vertices[point.source];
        v.uv = point.uv;
    }
}
} // namespace hmh
