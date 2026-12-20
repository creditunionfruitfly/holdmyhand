#include "contours.hpp"
#include "config.hpp"
#include "lookdev.hpp"
#include <algorithm>
#include <unordered_map>
#include <glm/geometric.hpp>

namespace hmh {
using namespace engine::render;
using glm::vec3;
namespace {
// Vlachos et al., Curved PN Triangles, §3.1. At t = 1/2 the cubic
// reduces to two projections and a shift from the linear midpoint.
// https://alex.vlachos.com/graphics/CurvedPNTriangles.pdf#page=3
vec3 curve(vec3 a, vec3 b, vec3 edge) {
    return (b * glm::dot(edge, b) - a * glm::dot(edge, a)) * .125f;
}

vec3 unit(vec3 sum, vec3 fallback) {
    float n = glm::dot(sum, sum);
    return n > config::floorLimit * config::floorLimit ? sum / std::sqrt(n) : fallback;
}

float midpoint(float a, float b) {
    const unsigned i = unsigned(a), j = unsigned(b);
    const unsigned sum = (i & 0xfefefe) + (j & 0xfefefe);
    return float((sum >> 1) + ((i | j) & 0x010101));
}
} // namespace

Contours::Contours(Scene& scene) : offset(unsigned(scene.vertices.size())) {
    for (unsigned pass = 0; pass < studio::contourPasses; ++pass) {
        split(scene);
        update(scene);
    }
}

void Contours::split(Scene& scene) {
    // One coverage sample at the close-up's focus distance, measured
    // across the horizontal gate. Make the split decision in bind space
    // so it cannot pop as the jaw opens or a tooth moves across a pixel.
    constexpr float sample =
        float(config::link) * studio::gate / (studio::faceLens * config::width * studio::stillSamples);
    auto& vertices = scene.vertices;
    for (unsigned d = scene.deform.firstDraw; d < scene.draws.size(); ++d) {
        auto& draw = scene.draws[d];
        const auto& name = scene.materials[draw.material].name;
        if (name != "portrait" && name != "Enamel")
            continue;
        const unsigned start = unsigned(edges.size());
        std::unordered_map<std::uint64_t, unsigned> index;
        index.reserve(draw.indexCount);
        const auto half = [&](unsigned a, unsigned b) {
            if (a > b)
                std::swap(a, b);
            const auto& left = vertices[a];
            const auto& right = vertices[b];
            const auto error = curve(left.normal, right.normal, right.position - left.position);
            if (glm::dot(error, error) < sample * sample)
                return 0u;
            const auto [it, added] =
                index.emplace((std::uint64_t(a) << 32) | b, offset + unsigned(edges.size()));
            if (added)
                edges.push_back({a, b});
            return it->second;
        };
        std::vector<unsigned> triangles;
        triangles.reserve(4 * draw.indexCount);
        const auto emit = [&](unsigned a, unsigned b, unsigned c) {
            triangles.insert(triangles.end(), {a, b, c});
        };
        for (unsigned i = draw.firstIndex; i < draw.firstIndex + draw.indexCount; i += 3) {
            const auto* p = scene.indices.data() + i;
            unsigned h[]{half(p[0], p[1]), half(p[1], p[2]), half(p[2], p[0])};
            if (h[0] && h[1] && h[2]) {
                for (int j = 0; j < 3; ++j)
                    emit(p[j], h[j], h[(j + 2) % 3]);
                emit(h[0], h[1], h[2]);
            } else if (!h[0] && !h[1] && !h[2]) {
                emit(p[0], p[1], p[2]);
            } else {
                // Rotate to the first split after an unsplit edge.
                int j = 0;
                while (!h[j] || h[(j + 2) % 3])
                    ++j;
                const auto a = p[j], b = p[(j + 1) % 3], c = p[(j + 2) % 3];
                const auto x = h[j], y = h[(j + 1) % 3];
                emit(a, x, c);
                if (y) {
                    emit(x, b, y);
                    emit(x, y, c);
                } else
                    emit(x, b, c);
            }
        }
        draw.firstIndex = unsigned(scene.indices.size());
        draw.indexCount = unsigned(triangles.size());
        scene.indices.insert(scene.indices.end(), triangles.begin(), triangles.end());
        batches.push_back({d, start, unsigned(edges.size())});
    }
    vertices.resize(offset + edges.size(), Vertex{.position = vec3(0)});
}

void Contours::update(Scene& scene) const {
    for (const auto batch : batches) {
        auto& draw = scene.draws[batch.draw];
        const bool face = scene.materials[draw.material].name == "portrait";
        for (unsigned i = batch.first; i < batch.end; ++i) {
            const auto& a = scene.vertices[edges[i].a];
            const auto& b = scene.vertices[edges[i].b];
            const vec3 d = b.position - a.position;
            const vec3 p = (a.position + b.position) * .5f + curve(a.normal, b.normal, d);
            const auto n = unit(a.normal + b.normal, a.normal);
            const auto t = unit(vec3(a.tangent) + vec3(b.tangent), vec3(a.tangent));
            auto& v = scene.vertices[offset + i];
            const float w = face ? (a.tangent.w + b.tangent.w) * .5f : a.tangent.w;
            v = {p, n, (a.uv + b.uv) * .5f, {t, w}, {v.position, midpoint(a.color.w, b.color.w)}};
            draw.minimum = glm::min(draw.minimum, p);
            draw.maximum = glm::max(draw.maximum, p);
        }
    }
}
} // namespace hmh
