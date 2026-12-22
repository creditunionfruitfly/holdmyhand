#pragma once
#include "shore.hpp"
#include "daylight.hpp"
#include <algorithm>
#include <stdexcept>
#include <numbers>

namespace hmh::gi::grid {
// A reflection capture fills ten squares. The river and bridge use
// another four. Use the two vacant squares below each capture and the
// three next to the native BRDF integral. RGB hold consecutive strips.
constexpr unsigned roadTiles = 2 * 2 + 3;
constexpr unsigned roadSteps = roadTiles * 3 * (integralSide - 1);
constexpr unsigned roadPixels = integralSide * (roadSteps + 1);
constexpr float roadLength = stepMetres * (nz - 1);

inline auto roadAddress(unsigned block, unsigned x, unsigned row) {
    const unsigned tile = block < 4 ? 8 + block / 2 : 11;
    const unsigned column = block < 4 ? block % 2 : block - 4 + 1;
    return ibl::channel(atlasSize, tile, 1 + column * integralSide + x,
                        1 + (block < 4 ? 3 * integralSide : 0) + row);
}

// Mips on the unused rows below L2. The sun azimuth shear makes the
// shadow vary much faster along the strip than across it. Retain the
// same transverse width at the last two levels.
struct Reduction {
    unsigned across, along, x, y;
    constexpr unsigned columns() const { return integralSide / across; }
    constexpr unsigned intervals() const { return (roadSteps + 3 * along - 1) / (3 * along); }
    auto address(unsigned i, unsigned row) const {
        return ibl::channel(atlasSize, 10, 1 + x + row, 1 + y + i);
    }
};
constexpr unsigned belowL2 = 3 * nx * ny;
constexpr Reduction narrow{3, 3, 0, belowL2};
constexpr Reduction middle{9, 9, 0, belowL2 + narrow.columns()};
constexpr Reduction farField{9, 27, middle.intervals() + 1, middle.y};
constexpr Reduction reductions[]{narrow, middle, farField};
static_assert(narrow.intervals() < side && farField.x + farField.intervals() < side);
static_assert(middle.y + middle.columns() <= side && integralSide % middle.across == 0);

class RoadLight {
    std::vector<float> values;
    struct Light {
        vec3 d;
        float energy;
    };
    std::vector<Light> rays;
    const float shear = sunlight().z / sunlight().x;
    const float span = roadLength + settsWidth * std::abs(shear);

  public:
    RoadLight(const SolarDisc& disc, unsigned width) : values(roadPixels) {
        // Irradiance on a horizontal receiver. Only attenuation is scalar.
        // The shader retains the measured colour and the paving normal.
        const vec3 luma(transport::red, transport::green, transport::blue);
        float total = 0;
        const float pitch = 2 * std::numbers::pi_v<float> / width;
        for (const auto& s : disc.samples) {
            const float a = std::atan2(s.direction.x, -s.direction.z);
            const float b = std::asin(s.direction.y);
            for (float j : {-.25f, .25f})
                for (float k : {-.25f, .25f}) {
                    const auto radius = std::cos(b + j * pitch);
                    const vec3 d(radius * std::sin(a + k * pitch), std::sin(b + j * pitch),
                                 -radius * std::cos(a + k * pitch));
                    const float w = glm::dot(luma, s.weight * day::direct) * std::max(0.f, d.y);
                    if (w > 0)
                        rays.push_back({d, w});
                    total += w;
                }
        }
        if (!(total > 0))
            throw std::runtime_error("No sunlight above the paving");
        for (auto& light : rays)
            light.energy /= total;
    }
    void row(const Bvh& scene, unsigned z) {
        for (unsigned i = 0; i < integralSide; ++i) {
            float open = 0;
            for (float a : {-.25f, .25f})
                for (float b : {-.25f, .25f}) {
                    const float x = ((i + .5f + a) / integralSide - .5f) * settsWidth;
                    const float u = start.z + ((z + b) * (1.f / roadSteps) - .5f) * span + roadLength * .5f;
                    const vec3 p(x, transport::offset, x * shear - u);
                    for (const auto& ray : rays)
                        if (!scene.blocked(p, ray.d))
                            open += ray.energy;
                }
            values[z * integralSide + i] = std::min(1.f, open * .25f);
        }
    }
    void write(Environment& atlas) const {
        for (unsigned block = 0; block < roadTiles; ++block)
            for (unsigned j = 0; j < integralSide; ++j)
                for (unsigned i = 0; i < integralSide; ++i) {
                    vec3 access;
                    for (unsigned k = 0; k < 3; ++k) {
                        const unsigned z = (block * 3 + k) * (integralSide - 1) + j;
                        access[k] = values[z * integralSide + i];
                    }
                    ibl::store(atlas, roadAddress(block, i, j),
                               {.5f + .5f * access.r, .5f * access.g, access.b});
                }
        for (auto level : reductions)
            for (unsigned j = 0; j <= level.intervals(); ++j)
                for (unsigned i = 0; i < level.columns(); ++i) {
                    vec3 access(0);
                    for (unsigned k = 0; k < 3; ++k) {
                        const auto z = (k * level.intervals() + j) * level.along;
                        // Box filter centred at the exact node. Clamp the two
                        // ends and share the last row with the next channel.
                        for (unsigned b = 0; b < level.along; ++b) {
                            const auto row = std::clamp(int(z + b) - int(level.along / 2), 0, int(roadSteps));
                            for (unsigned a = 0; a < level.across; ++a)
                                access[k] += values[row * integralSide + i * level.across + a];
                        }
                    }
                    ibl::store(atlas, level.address(i, j), access / float(level.across * level.along));
                }
    }
};
} // namespace hmh::gi::grid
