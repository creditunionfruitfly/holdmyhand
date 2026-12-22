#pragma once
#include <glm/glm.hpp>
#include <cstdint>
#include <array>
#include <limits>
#include <vector>

namespace hmh::gi {
using glm::vec3;
using Index = std::uint32_t;
constexpr float infinity = std::numeric_limits<float>::infinity();

struct Triangle {
    vec3 a, b, c;
    vec3 reflectance{};
    vec3 emission{};
    Index mask = ~Index{};
};
// Optional shared atlas. UVs stay indexed when the BVH partitions triangles.
struct Cutouts {
    std::vector<std::array<glm::vec2, 3>> uv;
    std::vector<std::uint8_t> covered;
    unsigned side = 0;
    bool opaque(Index id, float u, float v) const;
};
struct Hit {
    float t;
    Index index = ~Index{};
    explicit operator bool() const { return index != ~Index{}; }
};

// Finite world-space triangles. The closest and occlusion queries share a tree.
// A hit index addresses triangles(), whose order is fixed at construction.
class Bvh {
    struct Bounds {
        vec3 lo{infinity}, hi{-infinity};
        void include(vec3 point);
        void combine(const Bounds& other);
        void include(const Triangle& t);
        float area() const;
    };
    struct Node {
        Bounds bounds;
        Index first, count; // branch has zero count and two adjacent children
    };
    std::vector<Node> nodes;
    std::vector<Triangle> surfaces;
    Cutouts masks;
    void split(Index id, unsigned depth);
    template <bool any> Hit cast(vec3 origin, vec3 direction, float limit) const;

  public:
    explicit Bvh(std::vector<Triangle> triangles, Cutouts coverage = {});
    const auto& triangles() const { return surfaces; }
    Hit intersect(vec3 origin, vec3 direction, float limit = infinity) const;
    bool blocked(vec3 origin, vec3 direction, float limit = infinity) const;
};
} // namespace hmh::gi
