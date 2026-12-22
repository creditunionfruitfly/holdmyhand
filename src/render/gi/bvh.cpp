#include "bvh.hpp"
#include "transport-config.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace hmh::gi {
namespace {
constexpr unsigned stackSize = std::numeric_limits<Index>::digits;
vec3 centroid(const Triangle& t) {
    return (t.a + t.b + t.c) / 3.f;
}
bool valid(vec3 v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// Two-sided Möller–Trumbore. Offset the ray's origin at its emitter.
float distance(const Triangle& t, vec3 p, vec3 d, const Cutouts& masks) {
    const auto x = t.b - t.a, y = t.c - t.a;
    const auto a = glm::cross(d, y);
    const float det = glm::dot(x, a);
    if (det == 0)
        return infinity;
    const auto delta = p - t.a;
    const float u = glm::dot(a, delta) / det;
    if (u < 0 || u > 1)
        return infinity;
    const auto b = glm::cross(delta, x);
    const float v = glm::dot(b, d) / det;
    if (v < 0 || u + v > 1)
        return infinity;
    if (t.mask != ~Index{} && !masks.opaque(t.mask, u, v))
        return infinity;
    const float value = glm::dot(b, y) / det;
    return value > 0 ? value : infinity;
}
} // namespace

bool Cutouts::opaque(Index id, float u, float v) const {
    const auto& p = uv[id];
    const auto at = glm::clamp(p[0] * (1 - u - v) + p[1] * u + p[2] * v, 0.f, 1.f);
    const auto x = std::min(unsigned(at.x * side), side - 1);
    const auto y = std::min(unsigned(at.y * side), side - 1);
    return covered[std::size_t(y) * side + x] != 0;
}

void Bvh::Bounds::include(vec3 point) {
    lo = glm::min(lo, point);
    hi = glm::max(hi, point);
}
void Bvh::Bounds::combine(const Bounds& b) {
    lo = glm::min(lo, b.lo);
    hi = glm::max(hi, b.hi);
}
void Bvh::Bounds::include(const Triangle& t) {
    include(t.a);
    include(t.b);
    include(t.c);
}
float Bvh::Bounds::area() const {
    const auto d = glm::max(hi - lo, vec3(0));
    return 2 * (d.x * d.y + d.y * d.z + d.z * d.x);
}

Bvh::Bvh(std::vector<Triangle> triangles, Cutouts coverage)
    : surfaces(std::move(triangles)), masks(std::move(coverage)) {
    if (!masks.uv.empty()) {
        if (!masks.side || std::uint64_t(masks.side) * masks.side != masks.covered.size())
            throw std::invalid_argument("Invalid alpha coverage");
        for (const auto& uv : masks.uv)
            for (const auto& p : uv)
                if (!glm::all(glm::greaterThanEqual(p, glm::vec2(0))) ||
                    !glm::all(glm::lessThanEqual(p, glm::vec2(1))))
                    throw std::invalid_argument("Invalid atlas coordinates");
    }
    if (surfaces.empty())
        return;
    if (surfaces.size() > std::numeric_limits<Index>::max() / 2)
        throw std::length_error("Too many triangles for the light bake");
    for (const auto& t : surfaces) {
        if (t.mask != ~Index{} && t.mask >= masks.uv.size())
            throw std::invalid_argument("Missing coverage coordinates");
        if (!valid(t.a) || !valid(t.b) || !valid(t.c) || !valid(centroid(t)))
            throw std::invalid_argument("Invalid bake triangle");
    }
    nodes.reserve(surfaces.size());
    nodes.push_back({{}, 0, Index(surfaces.size())});
    split(0, 0);
}

void Bvh::split(Index id, unsigned depth) {
    constexpr unsigned bins = transport::buckets;
    auto& node = nodes[id];
    const auto first = surfaces.begin() + node.first, end = first + node.count;
    Bounds centres;
    for (auto it = first; it != end; ++it) {
        node.bounds.include(*it);
        centres.include(centroid(*it));
    }
    if (node.count == 1 || depth + 1 == stackSize)
        return;
    float best = (float(node.count) - transport::cost) * node.bounds.area();
    int axis = -1;
    unsigned division = 0;
    const auto extent = centres.hi - centres.lo;
    const auto bin = [&](const Triangle& t, int k) {
        const float x = (centroid(t)[k] - centres.lo[k]) / extent[k];
        return std::min(bins - 1, unsigned(x * bins));
    };
    for (int k = 0; k < 3; ++k) {
        if (extent[k] <= 0)
            continue;
        struct Bin {
            Bounds box;
            Index count{};
        };
        std::array<Bin, bins> rows{};
        for (auto it = first; it != end; ++it) {
            auto& row = rows[bin(*it, k)];
            row.box.include(*it);
            row.count++;
        }
        std::array<float, bins> prefix;
        Bounds left, right;
        Index total = 0;
        for (unsigned i = 0; i < bins - 1; ++i) {
            left.combine(rows[i].box);
            total += rows[i].count;
            prefix[i] = left.area() * total;
        }
        total = 0;
        for (unsigned i = bins - 1; i > 0; --i) {
            right.combine(rows[i].box);
            total += rows[i].count;
            const float score = right.area() * total + prefix[i - 1];
            if (score < best && total && total < node.count) {
                best = score;
                axis = k;
                division = i;
            }
        }
    }
    if (axis < 0)
        return;
    const auto pivot = std::partition(first, end, [&](const Triangle& t) { return bin(t, axis) < division; });
    const Node a{{}, node.first, Index(pivot - first)};
    const Node b{{}, node.first + a.count, node.count - a.count};
    const Index child = Index(nodes.size());
    node.first = child;
    node.count = 0;
    nodes.push_back(a);
    nodes.push_back(b);
    split(child, depth + 1);
    split(child + 1, depth + 1);
}

template <bool any> Hit Bvh::cast(vec3 p, vec3 d, float limit) const {
    Hit result{limit};
    if (nodes.empty() || !(limit > 0) || glm::dot(d, d) == 0 || !valid(p) || !valid(d))
        return result;
    // Handle the exact parallel case without ever multiplying zero by infinity.
    const auto parallel = glm::equal(d, vec3(0));
    const auto inv = 1.f / glm::mix(d, vec3(1), parallel);
    const auto entry = [&](Index id) {
        const auto& b = nodes[id].bounds;
        auto low = (b.lo - p) * inv, high = (b.hi - p) * inv;
        if (glm::any(parallel)) {
            for (int k = 0; k < 3; ++k)
                if (parallel[k]) {
                    if (p[k] < b.lo[k] || p[k] > b.hi[k])
                        return infinity;
                    low[k] = -infinity;
                    high[k] = infinity;
                }
        }
        const auto a = glm::min(low, high), z = glm::max(low, high);
        const auto enter = std::max(0.f, std::max(a.x, std::max(a.y, a.z)));
        return enter <= std::min(z.x, std::min(z.y, z.z)) ? enter : infinity;
    };
    struct Visit {
        Index id;
        float t;
    };
    std::array<Visit, stackSize> stack;
    unsigned used = 1;
    stack[0] = {0, entry(0)};
    while (used) {
        const auto [id, t] = stack[--used];
        if (t >= result.t)
            continue;
        const auto& node = nodes[id];
        if (node.count) {
            for (Index j = node.first; j < node.first + node.count; ++j) {
                const float time = distance(surfaces[j], p, d, masks);
                if (time < result.t) {
                    result = {time, j};
                    if constexpr (any)
                        return result;
                }
            }
        } else {
            Visit a{node.first, entry(node.first)}, b{node.first + 1, entry(node.first + 1)};
            if (b.t < a.t)
                std::swap(a, b);
            if (b.t < result.t)
                stack[used++] = b;
            if (a.t < result.t)
                stack[used++] = a;
        }
    }
    return result;
}
Hit Bvh::intersect(vec3 p, vec3 d, float limit) const {
    return cast<false>(p, d, limit);
}
bool Bvh::blocked(vec3 p, vec3 d, float limit) const {
    return bool(cast<true>(p, d, limit));
}
} // namespace hmh::gi
