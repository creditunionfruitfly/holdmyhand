#pragma once
#include "gi/grids.hpp"
#include "world/paris.hpp"
#include "world/streaming.hpp"
#include "temple-config.hpp"
#include <engine/animation/import.hpp>
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace hmh {
// The renderer publishes transforms for invisible nodes even off screen.
// Reserve leading instance slots for non-drawing contact volumes before
// importing the actors. A scale of (half length, radius, radius) describes
// a horizontal capsule. Equal scales describe a sphere.
class GroundLight {
    using Scene = engine::render::Scene;
    using Draw = engine::render::Draw;
    using V = glm::vec3;
    struct Source {
        unsigned node;
        float half, radius, lift;
    };
    std::vector<Source> rigid;
    // Heel, midfoot and toe on each shoe. Group in the rest pose.
    std::array<std::vector<unsigned>, 6> soles;

  public:
    unsigned count() const { return unsigned(rigid.size() + soles.size()); }
    void prepare(Scene& scene, const quay::Paris& set, const world::Passage* passage=nullptr) {
        using namespace quay;
        for (auto [node, id] : set.props) {
            if (!scene.nodes[node].name.starts_with("Pass-"))
                continue;
            switch (crossings[id].prop) {
            case Prop::barrel:
                rigid.push_back({node, barrelLength / 2, float(barrelRadius), 0});
                break;
            case Prop::keg:
                rigid.push_back({node, kegLength / 2, float(kegRadius), 0});
                break;
            case Prop::piano:
                rigid.push_back({node, caseWidth / 2, caseDepth / 2, caseDepth / 2});
                break;
            case Prop::girder:
                break; // Always above the near field.
            }
        }
        for (unsigned i=0;i<scene.nodes.size();++i) {
            const auto& name=scene.nodes[i].name;
            if (!name.starts_with("Gate-")) continue;
            if (passage && passage->city(i)) continue;
            if (passage && passage->sand(i)) {
                for(unsigned j=0;j<sahara::gates.size();++j)
                    if(sahara::gates[j].hazard==sahara::Hazard::tumble && name=="Gate-"+std::to_string(j))
                        rigid.push_back({i,float(sahara::stoneRadius),float(sahara::stoneRadius),0});
                continue;
            }
            for (unsigned j=0;j<temple::gates.size();++j)
                if (temple::gates[j].trap==temple::Trap::boulder && name=="Gate-"+std::to_string(j))
                    rigid.push_back({i,float(temple::stoneRadius),float(temple::stoneRadius),0});
        }
        // The per-chunk mask makes a round trip through a shader float.
        if (count() > std::numeric_limits<float>::digits)
            throw std::runtime_error("Too many moving contacts");
        Draw slot = scene.draws.at(0);
        scene.draws.insert(scene.draws.begin(), count(), slot);
        for (unsigned i = 0; i < count(); ++i) {
            scene.draws[i].node = unsigned(scene.nodes.size());
            scene.nodes.push_back({.name = "Ground contact", .visible = false});
        }
    }

    void bind(const Scene& scene, const engine::animation::Actor& actor) {
        std::vector<unsigned> ids;
        for (unsigned j = actor.firstDraw; j < actor.firstDraw + actor.drawCount; ++j) {
            auto& d = scene.draws[j];
            if (scene.materials[d.material].name != "Rubber")
                continue;
            ids.insert(ids.end(), scene.indices.begin() + d.firstIndex,
                       scene.indices.begin() + d.firstIndex + d.indexCount);
        }
        if (ids.empty())
            throw std::runtime_error("No shoe soles");
        std::ranges::sort(ids);
        ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
        auto z = [&](unsigned i) { return scene.vertices[i].position.z; };
        auto [low, high] = std::ranges::minmax(ids, {}, z);
        if (!(z(high) > z(low)))
            throw std::runtime_error("Flat sole extent");
        for (auto i : ids) {
            unsigned group = std::min(2u, unsigned(3 * (z(i) - z(low)) / (z(high) - z(low))));
            soles[group + 3 * (scene.vertices[i].position.x > 0)].push_back(i);
        }
        for (const auto& part : soles)
            if (part.empty())
                throw std::runtime_error("Incomplete sole");
    }

    void update(Scene& scene, const glm::mat4& world) const {
        unsigned i = 0;
        auto set = [&](V p, float half, float radius) {
            auto& m = scene.nodes[scene.draws[i++].node].local;
            m[0].x = half;
            m[1].y = m[2].z = radius;
            m[3] = glm::vec4(p, 1);
        };
        for (auto r : rigid)
            set(V(scene.nodes[r.node].local[3]) + V(0, r.lift, 0), r.half, r.radius);
        for (const auto& part : soles) {
            V lo(std::numeric_limits<float>::max()), hi = -lo;
            for (auto id : part) {
                V p = world * glm::vec4(scene.vertices[id].position, 1);
                lo = glm::min(lo, p);
                hi = glm::max(hi, p);
            }
            const float radius = (hi.x - lo.x) / 2;
            auto p = (lo + hi) * .5f;
            p.y = lo.y + radius;
            set(p, radius, radius);
        }
    }

    unsigned mask(const Scene& scene, const Draw& draw) const {
        const auto& placement = scene.nodes[draw.node].world;
        const float z0 = placement[3].z + draw.minimum.z, z1 = placement[3].z + draw.maximum.z;
        unsigned bits = 0;
        for (unsigned i = 0; i < count(); ++i) {
            if(i<rigid.size() && !scene.nodes[rigid[i].node].visible) continue;
            const auto& m = scene.nodes[scene.draws[i].node].world;
            const float reach = m[1].y + gi::grid::stepMetres;
            if (m[3].y <= reach + gi::grid::start.y && m[3].z >= z0 - reach && m[3].z <= z1 + reach)
                bits |= 1u << i;
        }
        return bits;
    }
};
} // namespace hmh
