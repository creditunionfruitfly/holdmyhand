#pragma once
#include "guides.hpp"
#include "lookdev.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace hmh::hair {
// Four optical depth layers starting at the sunward surface. Integrate
// projected fibre area, independent of the shape of the camera-facing strip.
class Opacity {
    static constexpr unsigned layers = glm::vec4::length();
    static constexpr float cell = studio::span;
    using vec3 = glm::vec3;
    struct Column {
        float front;
        std::array<float, layers> area;
    };
    struct Spot {
        unsigned base;
        float x, y, z;
    };
    glm::mat3 worldToLight{};
    vec3 centre{};
    std::vector<Column> grid;
    std::vector<Spot> segments;
    static constexpr unsigned side = studio::pixels / 2;

    Spot locate(vec3 p) const {
        const auto q = worldToLight * (p - centre);
        const float x = std::clamp(q.x + side / 2, 0.f, float(side - 2));
        const float y = std::clamp(q.y + side / 2, 0.f, float(side - 2));
        return {unsigned(y) * side + unsigned(x), x - std::floor(x), y - std::floor(y), q.z};
    }
    template <typename F> static void neighbours(Spot s, F apply) {
        apply(s.base, (1 - s.x) * (1 - s.y));
        apply(s.base + 1, s.x * (1 - s.y));
        apply(s.base + side, (1 - s.x) * s.y);
        apply(s.base + side + 1, s.x * s.y);
    }

  public:
    // Fraction of each unit optical interval intersected by the ray.
    // The centres are indexed in order from the illuminated surface.
    static glm::vec4 crossed(float depth) {
        return glm::clamp((glm::vec4(depth) - glm::vec4(0, 1, 2, 3)) + .5f, 0.f, 1.f);
    }

    // Only the integrated shadow is needed by the receiving surfaces.
    // Segment handles and the four-way scatter stay with the card builder.
    std::span<const std::byte> shadow() const { return std::as_bytes(std::span(grid)); }
    std::span<std::byte> receive(vec3 scalp, vec3 sun) {
        centre = scalp;
        const auto ref = std::abs(sun.x) > std::abs(sun.y) ? vec3(0, 1, 0) : vec3(1, 0, 0);
        const auto x = glm::normalize(glm::cross(sun, ref));
        const auto y = glm::cross(sun, x);
        worldToLight = glm::transpose(glm::mat3(x, y, sun)) / cell;
        grid.resize(side * side);
        return std::as_writable_bytes(std::span(grid));
    }
    void build(const Guides& groom, vec3 scalp, vec3 sun) {
        receive(scalp, sun);
        std::ranges::fill(grid, Column{-float(side), {}});
        segments.resize(groom.size() * cfg::points);
        for (unsigned i = 0; i < groom.size(); ++i)
            for (unsigned j = 0; j < cfg::points; ++j) {
                const auto s = locate(groom.point(i, j));
                segments[i * cfg::points + j] = s;
                neighbours(s, [&](unsigned id, float w) {
                    auto& column = grid[id];
                    column.front = std::max(column.front, s.z - (1 - w));
                });
            }
        const float width = (2 * studio::filamentRadius / cell) * float(cfg::strands) / float(groom.size());
        for (unsigned i = 0; i < groom.size(); ++i) {
            auto a = groom.point(i, 0);
            for (unsigned j = 1; j < cfg::points; ++j) {
                const auto b = groom.point(i, j);
                const auto d = worldToLight * (b - a);
                const float area = width * std::sqrt(d.x * d.x + d.y * d.y);
                const auto s = segments[i * cfg::points + j];
                neighbours(s, [&](unsigned id, float w) {
                    auto& column = grid[id];
                    const float z = std::clamp(column.front - s.z, 0.f, float(layers - 1));
                    const unsigned l = unsigned(z);
                    const float f = z - l;
                    column.area[l] += w * area * (1 - f);
                    column.area[std::min(l + 1, layers - 1)] += w * area * f;
                });
                a = b;
            }
        }
    }
    // Interpolate across the layer boundary so a passing lock does not
    // switch an entire sample on or off. Return sun and two-sided escape.
    float sunlight(vec3 p) const { return resolve<false>(locate(p)).x; }
    glm::vec2 visibility(vec3 p) const { return resolve(locate(p)); }
    glm::vec2 visibility(unsigned guide, unsigned point) const {
        return resolve(segments[guide * cfg::points + point]);
    }

  private:
    template <bool scatter = true> glm::vec2 resolve(Spot s) const {
        float front = 0, total = 0;
        neighbours(s, [&](unsigned id, float w) {
            const auto& c = grid[id];
            const auto depth = c.front - s.z;
            // Scale all four layers together. Keep the ordered sums, since
            // rounding at a half step changes the packed visibility byte.
            const glm::vec4 a = glm::vec4(c.area[0], c.area[1], c.area[2], c.area[3]) * w;
            if constexpr (scatter) {
                total += a.x;
                total += a.y;
                total += a.z;
                total += a.w;
            }
            if (depth <= -.5f)
                return;
            const glm::vec4 cut = a * crossed(depth);
            front += cut.x;
            front += cut.y;
            front += cut.z;
            front += cut.w;
        });
        if constexpr (!scatter)
            return {1 / (1 + front), 0};
        // Store reciprocal optical depth. This retains useful precision at
        // dense locks and defers spectral transmission to the material.
        return {1 / (1 + front), (1 / (1 + front) + 1 / (1 + std::max(0.f, total - front))) * .5f};
    }
};
} // namespace hmh::hair
