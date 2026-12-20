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
    return texture;
}
} // namespace

Cards::Cards(Scene& scene, const Guides& groom, unsigned headNode)
    : vertex(unsigned(scene.vertices.size())), batch(unsigned(scene.draws.size())), tints(groom.size()) {
    Sfc32 rng(config::seed);
    const int texture = int(scene.textures.size());
    scene.textures.push_back(fibres(rng));
    const auto material = unsigned(scene.materials.size());
    scene.materials.push_back({.name = "Sandy blonde", .roughness = roughness, .cutoff = threshold,
                               .albedo = texture, .doubleSided = true, .coat = coat});
    const auto first = unsigned(scene.indices.size());
    scene.vertices.resize(vertex + groom.size() * cfg::points * 3);
    for (unsigned i = 0; i < groom.size(); ++i) {
        tints[i] = 1 + variation * (2 * noise(rng) - 1);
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
                scene.vertices[next++] = {position, normal, {u * .5f + .5f, t}, {tangent, 1},
                                          {vec3(tints[i]), 1}};
                draw.minimum = glm::min(draw.minimum, position);
                draw.maximum = glm::max(draw.maximum, position);
            }
        }
    }
    ++scene.deform.revision;
}
} // namespace hmh::hair
