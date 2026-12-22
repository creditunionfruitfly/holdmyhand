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
    Cutouts atlas;
    atlas.side = 2;
    atlas.covered = {0, 1, 1, 0};
    atlas.uv.push_back({glm::vec2(0), glm::vec2(1, 0), glm::vec2(0, 1)});
    auto leaf = tile;
    leaf.mask = 0;
    auto wall = tile;
    wall.a.z = wall.b.z = wall.c.z = -1.f;
    Bvh tree({wall, leaf}, atlas);
    const vec3 behind(.25f, .25f, 1), edge(.75f, .125f, 1), down(0, 0, -1);
    if (tree.intersect(behind, down).t != 2 || tree.blocked(behind, down, 1.5f) ||
        tree.intersect(edge, down).t != 1 || !tree.blocked(edge, down, 1.5f))
        return 10;
    try {
        Bvh missing({leaf});
        return 11;
    } catch (const std::invalid_argument&) {
    }
    std::cout << scene.triangles().size() << " triangles with edge and occlusion queries\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
