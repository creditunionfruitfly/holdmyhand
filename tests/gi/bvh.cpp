#include "render/gi/bvh.hpp"
#include "transport-config.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace hmh::gi;

int main() try {
    if (Bvh({}).intersect({}, {0, 0, 1}))
        return 1;
    const Triangle tile{{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    Bvh same(std::vector<Triangle>(transport::paths, tile));
    if (same.blocked({0, 0, 1}, {0, 0, -1}, 1) || !same.blocked({0, 0, 1}, {0, 0, -1}, 2))
        return 2;
    if (same.blocked({1, 1, -1}, {0, 0, 1}) || same.intersect({0, 0, 0}, {0, 0, 1}))
        return 3;
    if (same.intersect({0, 0, 0}, {}) || same.blocked({0, 0, 1}, {0, 0, 1}))
        return 4;
    try {
        Bvh invalid({{{infinity, 0, 0}, {}, {}}});
        return 5;
    } catch (const std::invalid_argument&) {
    }

    // Each reversed input layer consists of two triangles meeting on the
    // diagonal. Test exact shared edges, slab boundaries and oblique rays.
    std::vector<Triangle> surfaces;
    for (unsigned i = 0; i < transport::paths; ++i) {
        const float z = float(transport::paths - i);
        surfaces.push_back({{0, 0, z}, {0, 1, z}, {1, 1, z}});
        surfaces.push_back({{0, 0, z}, {1, 1, z}, {1, 0, z}});
    }
    surfaces.push_back({{}, {}, {}});
    const Bvh scene(std::move(surfaces));
    for (unsigned i = 0; i < transport::paths; ++i) {
        const float x = float(i) / transport::paths;
        const vec3 p{x, x, float(i) + .5f};
        const Hit a = scene.intersect(p, {0, 0, 1});
        if (!a || a.t != .5f || scene.triangles()[a.index].a.z != float(i + 1))
            return 6;
        const Hit b = scene.intersect(p, {0, 0, -1});
        if (bool(b) != (i > 0) || (b && b.t != .5f))
            return 7;
        const auto ray = glm::normalize(vec3(.5f - x, 0, 1));
        const auto hit = scene.intersect(p, ray);
        if (!hit || std::abs(hit.t * ray.z - .5f) > std::numeric_limits<float>::epsilon())
            return 8;
        if (!scene.blocked(p, ray, 1.f) || scene.blocked(p, ray, .25f))
            return 9;
    }
    std::cout << scene.triangles().size() << " triangles with edge and occlusion queries\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
