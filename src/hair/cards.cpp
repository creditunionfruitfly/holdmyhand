#include "cards.hpp"
#include "lookdev.hpp"
#include "core/simulation.hpp"
#include <algorithm>
#include <cmath>

namespace hmh::hair {
using namespace studio;
using glm::vec3;
using namespace engine::render;
namespace {
float noise(Sfc32& rng) {
    return float(rng.next()) / float(UINT32_MAX);
}

Texture fibres(Sfc32& rng) {
    Texture texture{"Groom filaments", pixels, pixels, 1, Format::srgb8, {}};
    texture.bytes.resize(pixels * pixels * 4);
    for (unsigned x = 0; x < pixels; ++x) {
        const float distance = std::abs((x + .5f) / pixels * 2 - 1);
        const float value = 1 + variation * (noise(rng) - .5f) * 2;
        const float length = 1 - (1 - tipStart) * noise(rng);
        const bool edge = noise(rng) < distance * distance * distance;
        for (unsigned y = 0; y < pixels; ++y) {
            const auto offset = 4 * (x + y * pixels);
            const float t = (y + .5f) / pixels;
            const auto colour = glm::mix(root, pigment, glm::smoothstep(0.f, 1 - tipStart, t)) * value;
            for (unsigned i = 0; i < 3; ++i) texture.bytes[offset+i] = std::uint8_t(colour[i]);
            texture.bytes[offset+3] = t < length && !edge ? 255 : 0;
        }
    }
    // The fine filaments can be many times narrower than a screen pixel.
    // Average coverage in the mip chain before the alpha test. Use the RMS
    // of the sRGB swatch for colour and extend that pigment under the mask.
    unsigned origin = 0;
    for (auto n = pixels; n > 1; n /= 2) {
        auto& bytes = texture.bytes;
        const auto end = unsigned(bytes.size());
        for (unsigned y = 0; y < n; y += 2) {
            for (unsigned x = 0; x < n; x += 2) {
                for (unsigned c = 0; c < 4; ++c) {
                    float sum = 0;
                    for (unsigned k : {0u, 1u, n, n + 1}) {
                        const float v = bytes[origin + (y * n + x + k) * 4 + c];
                        sum += c == 3 ? v : v * v;
                    }
                    bytes.push_back(std::uint8_t(std::round(c == 3 ? sum / 4 : std::sqrt(sum / 4))));
                }
            }
        }
        origin = end;
        ++texture.levels;
    }
    return texture;
}
} // namespace

Cards::Cards(Scene& scene, const Guides& groom, unsigned headNode)
    : vertex(unsigned(scene.vertices.size())), batch(unsigned(scene.draws.size())), tints(groom.size()) {
    Sfc32 rng(config::seed);
    const int texture = int(scene.textures.size());
    scene.textures.push_back(fibres(rng));
    const auto material = unsigned(scene.materials.size());
    scene.materials.push_back({.name = "Sandy blonde", .base = {vec3(1 + variation), 1},
                               .roughness = roughness, .cutoff = threshold,
                               .albedo = texture, .doubleSided = true, .coat = coat});
    const auto first = unsigned(scene.indices.size());
    scene.vertices.resize(vertex + groom.size() * cfg::points * 3);
    for (unsigned i = 0; i < groom.size(); ++i) {
        const float gain = 1 + variation * (2 * noise(rng) - 1);
        // Same previous-position/RGB8 convention as animation::Player.
        tints[i] = float(unsigned(std::round(255 * gain / (1 + variation))) * 0x010101u);
        for (unsigned j = 1; j < cfg::points; ++j)
            for (unsigned k : {0u, 1u}) {
                const unsigned a = vertex + (i * cfg::points + j - 1) * 3 + k;
                scene.indices.insert(scene.indices.end(), {a, a + 1, a + 3, a + 1, a + 4, a + 3});
            }
    }
    scene.draws.push_back({headNode, material, first, unsigned(scene.indices.size() - first), {}, {}});
}

void Cards::update(Scene& scene, const Guides& groom, vec3 eye) const {
    auto& draw = scene.draws[batch];
    draw.minimum = draw.maximum = groom.point(0, 0);
    auto next = vertex;
    for (unsigned i = 0; i < groom.size(); ++i) {
        vec3 width(1, 0, 0);
        for (unsigned j = 0; j < cfg::points; ++j) {
            const float t = float(j) / (cfg::points - 1);
            const vec3 p = groom.point(i, j);
            const vec3 a = groom.point(i, j == 0 ? 0 : j - 1);
            const vec3 b = groom.point(i, std::min(cfg::points - 1, j + 1));
            const vec3 along = glm::normalize(b - a);
            const vec3 side = glm::cross(along, eye - p);
            if (glm::dot(side, side) > cfg::epsilon * cfg::epsilon) width = glm::normalize(side);
            const vec3 facing = glm::normalize(glm::cross(width, along));
            const float r = span * .5f * glm::mix(1.f, tipWidth, glm::smoothstep(tipStart, 1.f, t));
            for (float u : {-1.f, 0.f, 1.f}) {
                const vec3 position = p + width * (r * u);
                const vec3 normal = glm::normalize(facing + (depth * u) * width);
                const vec3 tangent = glm::cross(along, normal);
                const auto uv = (glm::vec2(u * .5f + .5f, t) * float(pixels - 1) + .5f) / float(pixels);
                auto& v = scene.vertices[next++];
                v = {position, normal, uv, {tangent, 1}, {v.position, tints[i]}};
                draw.minimum = glm::min(draw.minimum, position);
                draw.maximum = glm::max(draw.maximum, position);
            }
        }
    }
    ++scene.deform.revision;
}
} // namespace hmh::hair
