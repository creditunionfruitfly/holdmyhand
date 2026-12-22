#pragma once
#include "rig/performance.hpp"
#include "lookdev.hpp"
#include <algorithm>
#include <array>
#include <stdexcept>
#include <numbers>
#include <limits>
#include <span>

namespace hmh {
// Attach the existing liner, lashes and tear line to the outer eyelid edges.
// Only the render mesh is affected. The previous positions are retained.
class Lids {
    struct Ring {
        unsigned skin, first;
        glm::vec3 origin;
    };
    struct Lash {
        unsigned first, anchor;
        float t;
        glm::vec3 root;
    };
    struct Shadow {
        unsigned id, a, b;
        float t;
    };
    std::vector<Shadow> margin;
    std::vector<unsigned> globe;
    std::vector<Ring> rim;
    std::vector<Lash> fibres;
    template <std::size_t N> using Rows = std::array<std::array<unsigned, N>, 2>;
    Rows<std::size(studio::lid::upper[0])> highIds{};
    Rows<std::size(studio::lid::lower[0])> lowIds{};

    // A costume export can move the entire head. Measure addresses on the
    // actor in this scene and keep the authored order within each material.
    static unsigned start(const engine::render::Scene& scene, const rig::Performer& her,
                          std::string_view material) {
        const auto& a = her.actor;
        unsigned base = unsigned(a.rig.vertices.size());
        for (unsigned i = a.firstDraw; i < a.firstDraw + a.drawCount; ++i) {
            const auto& draw = scene.draws.at(i);
            if (scene.materials.at(draw.material).name != material) continue;
            for (unsigned k = draw.firstIndex; k < draw.firstIndex + draw.indexCount; ++k)
                base = std::min(base, scene.indices.at(k) - a.firstVertex);
        }
        if (base == a.rig.vertices.size()) throw std::runtime_error("Missing lid surface");
        return base;
    }
    unsigned joint;
    glm::mat4 bind;

    template <std::size_t N> static glm::vec3 at(const std::array<glm::vec3, N>& row, float x) {
        std::size_t j = 1;
        while (j + 1 < N && x > row[j].x)
            ++j;
        const auto a = row[j - 1], b = row[j];
        const auto t = std::clamp((x - a.x) / std::max(b.x - a.x, float(config::floorLimit)), 0.f, 1.f);
        return glm::mix(a, b, t);
    }
    void attach(const engine::render::Scene& scene, unsigned first, std::span<const unsigned> contour,
                unsigned tube, unsigned lashes, unsigned count) {
        using namespace studio::lid;
        if (first + std::size_t(lashes) + std::size_t(count) * sections * 2 > scene.vertices.size())
            throw std::runtime_error("Missing lashes");
        const auto point = [&](unsigned i) { return scene.vertices.at(std::size_t(first) + i).position; };
        const auto start = unsigned(rim.size());
        for (auto i : contour) {
            glm::vec3 centre(0);
            for (unsigned k = 0; k < sides; ++k)
                centre += point(tube + k);
            centre /= sides;
            if (!(glm::length(centre - point(i)) < maxOffset))
                throw std::runtime_error("Mismatched eyelid topology");
            rim.push_back({i, tube, centre});
            tube += sides;
        }
        for (unsigned i = 0; i < count; ++i) {
            const unsigned firstPair = lashes + i * sections * 2;
            auto root = (point(firstPair) + point(firstPair + 1)) * .5f;
            Lash sample{firstPair, start, 0, root};
            float best = maxOffset;
            for (unsigned j = start; j + 1 < rim.size(); ++j) {
                const auto p = rim[j].origin, d = rim[j + 1].origin - p;
                const auto t = std::clamp(glm::dot(root - p, d) / glm::dot(d, d), 0.f, 1.f);
                const float r = glm::length(root - (p + t * d));
                if (r < best) {
                    best = r;
                    sample.anchor = j;
                    sample.t = t;
                }
            }
            if (best >= maxOffset)
                throw std::runtime_error("Lash does not meet its liner");
            fibres.push_back(sample);
        }
    }

  public:
    Lids(const engine::render::Scene& scene, const rig::Performer& her) {
        using namespace studio::lid;
        const auto& a = her.actor;
        const auto face = start(scene, her, "portrait");
        const auto lashes = start(scene, her, "Upper lashes");
        const auto tears = start(scene, her, "Tearline");
        for (unsigned side = 0; side < 2; ++side) {
            for (unsigned j = 0; j < highIds[side].size(); ++j) highIds[side][j] = face + upper[side][j];
            for (unsigned j = 0; j < lowIds[side].size(); ++j) lowIds[side][j] = face + lower[side][j];
        }
        joint = unsigned(a.rig.bone("head"));
        const auto it = std::ranges::find(a.rig.bindings, joint, &engine::animation::Binding::bone);
        if (it == a.rig.bindings.end())
            throw std::runtime_error("Missing head binding");
        bind = it->inverseBind;
        std::vector<bool> seen(a.rig.vertices.size());
        for (unsigned i = a.firstDraw; i < a.firstDraw + a.drawCount; ++i) {
            const auto& draw = scene.draws.at(i);
            const auto& name = scene.materials.at(draw.material).name;
            if (name != "Iris" && name != "Globe" && name != "portrait")
                continue;
            for (auto k = draw.firstIndex; k < draw.firstIndex + draw.indexCount; ++k) {
                const auto id = scene.indices[k] - a.firstVertex;
                if (seen.at(id))
                    continue;
                seen[id] = true;
                if (name != "portrait") {
                    globe.push_back(id);
                    continue;
                }
                const auto& vs = a.rig.vertices;
                const auto p = vs[id].position;
                const auto& rimIds = highIds[p.x < 0];
                float d2 = std::numeric_limits<float>::max();
                Shadow nearest{};
                for (unsigned j = 1; j < std::size(rimIds); ++j) {
                    const auto q = vs.at(rimIds[j - 1]).position, e = vs.at(rimIds[j]).position - q;
                    const auto t = std::clamp(glm::dot(p - q, e) / glm::dot(e, e), 0.f, 1.f);
                    const auto d = p - (q + t * e);
                    if (glm::dot(d, d) < d2) {
                        d2 = glm::dot(d, d);
                        nearest = {id, rimIds[j - 1], rimIds[j], t};
                    }
                }
                const float strength = std::exp2(-d2 / (4 * upperRadius * upperRadius));
                if (strength > 1.f / 255)
                    margin.push_back(nearest);
            }
        }
        for (unsigned side = 0; side < 2; ++side) {
            const auto at = unsigned(lashes + liner[side] + std::size(upper[side]) * sides);
            attach(scene, a.firstVertex, highIds[side], lashes + liner[side], at, upperCount);
            attach(scene, a.firstVertex, lowIds[side], tears + tear[side], at + upperCount * 2 * sections, lowerCount);
        }
    }
    void update(engine::render::Scene& scene, const rig::Performer& her) const {
        using namespace studio::lid;
        using glm::vec2;
        using glm::vec3;
        const auto& a = her.actor;
        const auto transform = her.player.joints()[joint] * bind;
        const auto rot = glm::mat3(transform);
        auto* v = scene.vertices.data() + a.firstVertex;
        const auto* rest = a.rig.vertices.data();
        // Taper the liner into the fold in metres, even when a blink
        // stretches the lid. The cheek depth occupies the positive range.
        for (auto m : margin) {
            const vec3 shift = v[m.id].position - glm::mix(v[m.a].position, v[m.b].position, m.t);
            v[m.id].tangent.w = -std::exp2(-glm::dot(shift, shift) / (4 * upperRadius * upperRadius));
        }
        std::array<std::array<vec3, std::size(upper[0])>, 2> high;
        std::array<std::array<vec3, std::size(lower[0])>, 2> low, restLow;
        const auto local = [&](vec3 p) {
            auto x = glm::transpose(rot) * (p - vec3(transform[3]));
            x.x = std::abs(x.x);
            return x;
        };
        for (unsigned i = 0; i < 2; ++i) {
            for (unsigned j = 0; j < high[i].size(); ++j)
                high[i][j] = local(v[highIds[i][j]].position);
            for (unsigned j = 0; j < low[i].size(); ++j) {
                low[i][j] = local(v[lowIds[i][j]].position);
                restLow[i][j] = rest[lowIds[i][j]].position;
                restLow[i][j].x = std::abs(restLow[i][j].x);
            }
        }
        // Cosine-weighted solid angle of the opening between two edges.
        for (auto id : globe) {
            auto p = local(v[id].position);
            unsigned i = rest[id].position.x < 0;
            const auto fraction = [&](vec3 q, float radius) {
                const float dy = q.y - p.y, dz = std::max(q.z - p.z, radius);
                return dy / std::sqrt(dy * dy + dz * dz);
            };
            const auto upperView = fraction(at(high[i], p.x), upperRadius);
            const auto lowerView = fraction(at(low[i], p.x), lowerRadius);
            v[id].tangent.w = std::max(0.f, (upperView - lowerView) * .5f);
        }
        for (const auto& r : rim)
            for (unsigned j = 0; j < sides; ++j) {
                const auto id = r.first + j;
                v[id].position = v[r.skin].position + rot * (rest[id].position - r.origin);
            }
        for (const auto& hair : fibres) {
            const auto i = rim[hair.anchor].skin, j = rim[hair.anchor + 1].skin;
            const auto start = glm::mix(v[i].position, v[j].position, hair.t);
            const auto from = glm::mix(rest[i].position, rest[j].position, hair.t);
            const auto to = glm::transpose(rot) * (start - vec3(transform[3]));
            const auto meridian = [](vec3 p) {
                p -= studio::eyeCentre;
                return glm::normalize(vec2(p.z, p.y));
            };
            const auto m = meridian(from), n = meridian(to);
            auto c = glm::dot(m, n), s = m.x * n.y - n.x * m.y;
            const float open = from.y - at(restLow[from.x < 0], std::abs(from.x)).y;
            // Opening tracks the globe. Closing sweeps the bristles
            // from standing above the lid to lying against the cheek.
            if (open > upperRadius && to.y < from.y) {
                const float sweep =
                    std::clamp((to.y - from.y) / open, -1.f, 0.f) * std::numbers::pi_v<float> * .5f;
                c = std::cos(sweep);
                s = std::sin(sweep);
            }
            for (unsigned k = 0; k < 2 * sections; ++k) {
                const auto id = hair.first + k;
                const auto d = rest[id].position - hair.root;
                v[id].position = start + rot * vec3(d.x, c * d.y + s * d.z, c * d.z - s * d.y);
            }
        }
    }
};
} // namespace hmh
