#pragma once
#include "day.hpp"
#include "grids.hpp"

namespace hmh::gi::grid {
namespace ibl = engine::materials::ibl;
constexpr unsigned reachSide = 2 * integralSide;
static_assert(reachSide * 2 <= side);

inline void reachRow(Environment& atlas, const Bvh& scene, const SolarDisc& disc, unsigned y) {
    float z = start.z + (crossing - start.z) * (y + .5f) / reachSide;
    for (unsigned x = 0; x < reachSide; ++x) {
        const vec3 p(bank + riverWidth * (x + .5f) / reachSide, waterY + transport::offset, -z);
        auto address = ibl::channel(atlasSize, 9, 1 + reachSide + x, 1 + reachSide + y);
        ibl::store(atlas, address, disc.visible(scene, p));
    }
}

// A vertical integral of premultiplied radiance and coverage. The
// fragment program can filter the projected arches over the reflected
// slope footprint with two endpoints, regardless of the blur radius.
constexpr unsigned archIntervals = integralSide - 1;
inline void archColumn(Environment& atlas, const Tracer& tracer, unsigned x) {
    const float east = bank + riverWidth * (x + .5f) / reachSide;
    const vec3 camera(centre.x, 2 * waterY - centre.y, -centre.z);
    const float pitch = bridgeDeck / (2 * archIntervals);
    vec3 total{};
    float covered = 0;
    for (unsigned y = 0; y <= archIntervals; ++y) {
        if (y) {
            const vec3 target(east, waterY + pitch * (y - .5f), -crossing);
            const vec3 d = glm::normalize(target - camera);
            const vec3 p = target + d * (lampHeight / d.z);
            const float extent = (bridgeDeck + 2 * lampHeight) / -d.z;
            if (tracer.surfaces().blocked(p, d, extent)) {
                vec3 colour{};
                for (unsigned s = 0; s < transport::paths; ++s)
                    colour += tracer.radiance(p, d, s);
                total += colour / float(transport::paths);
                covered += 1;
            }
        }
        const auto address = [&](unsigned row) {
            return ibl::channel(atlasSize, 8, 1 + reachSide + x, 1 + reachSide + row);
        };
        ibl::store(atlas, address(y), total);
        ibl::store(atlas, address(y + integralSide), vec3(covered));
    }
}

} // namespace hmh::gi::grid
