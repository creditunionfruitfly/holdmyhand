#pragma once
#include "rig/performance.hpp"
#include "lookdev.hpp"
#include "iris.hpp"
#include <algorithm>
#include <array>
#include <limits>
#include <map>

namespace hmh {
// Analytic normal of the outer optical surface. The colour rings and
// pupil remain on the animated iris. No additional translucent draw.
class FeatureNormals {
    struct Lens {
        unsigned bone{};
        glm::mat3 fromBind{};
        struct Point {
            unsigned id;
            glm::vec3 normal;
            glm::vec2 location;
        };
        std::vector<Point> points;
    };
    Lens lenses[2];
    std::vector<unsigned> tongue;
    struct Crown {
        unsigned id;
        glm::vec2 uv;
        float central;
    };
    std::vector<Crown> enamel;

    // Each tooth is an island, including during jaw and head movement.
    // Parameterise from the cutting edge towards the gum in bind space.
    void arch(const engine::render::Scene& scene, const std::vector<unsigned>& ids) {
        std::map<unsigned, std::vector<unsigned>> neighbours;
        for (unsigned j = 0; j < ids.size(); ++j) {
            const unsigned i = ids[j], k = ids[j - j % 3 + (j + 1) % 3];
            neighbours[i].push_back(k);
            neighbours[k].push_back(i);
        }
        if (neighbours.empty())
            throw std::runtime_error("Missing teeth");
        while (!neighbours.empty()) {
            const auto seed = neighbours.begin()->first;
            std::vector<unsigned> stack{seed}, tooth;
            auto lo = scene.vertices[seed].position, hi = lo;
            while (!stack.empty()) {
                const auto id = stack.back();
                stack.pop_back();
                if (auto node = neighbours.extract(id)) {
                    const auto p = scene.vertices[id].position;
                    lo = glm::min(lo, p);
                    hi = glm::max(hi, p);
                    tooth.push_back(id);
                    for (unsigned k : node.mapped())
                        stack.push_back(k);
                }
            }
            if (!(hi.y > lo.y && hi.x > lo.x))
                throw std::runtime_error("Empty crown");
            const bool upper = hi.y > studio::incisorY;
            // Only the central pair lie within one crown width of the midline.
            const bool central = std::abs((lo.x + hi.x) * .5f) < hi.x - lo.x;
            for (auto id : tooth) {
                const auto p = scene.vertices[id].position;
                const float t = (p.y - lo.y) / (hi.y - lo.y);
                enamel.push_back({id, {p.z, upper ? t : 1 - t}, central ? 1.f : -1.f});
            }
        }
    }
    struct Cheek {
        unsigned id;
        float depth;
    };
    std::vector<Cheek> portrait;

    // The portrait atlas spans the lips and inner cheek. Weld UV seams
    // only for this flood, stopping before the inner and outer lips meet.
    void lining(const engine::render::Scene& scene, std::vector<unsigned>& ids) {
        using namespace studio;
        if (ids.empty())
            throw std::runtime_error("Missing portrait");
        using Key = std::array<float, 3>;
        const auto key = [&](unsigned id) {
            auto p = scene.vertices[id].position;
            return Key{p.x, p.y, p.z};
        };
        std::map<Key, std::vector<unsigned>> adjacent;
        const glm::vec3 target(0, incisorY, mouthZ);
        float nearest = std::numeric_limits<float>::max();
        Key seed{};
        for (unsigned j = 0; j < ids.size(); ++j) {
            unsigned id = ids[j];
            unsigned next = ids[j - j % 3 + (j + 1) % 3];
            const auto p = scene.vertices[id].position;
            if (p.z > lipCut)
                continue;
            auto& ring = adjacent[key(id)];
            if (scene.vertices[next].position.z <= lipCut) {
                ring.push_back(next);
                adjacent[key(next)].push_back(id);
            }
            const auto r = glm::dot(p - target, p - target);
            if (r < nearest) {
                nearest = r;
                seed = key(id);
            }
        }
        const auto count = adjacent.size();
        std::vector<Key> stack{seed};
        while (!stack.empty()) {
            auto pt = stack.back();
            stack.pop_back();
            if (auto node = adjacent.extract(pt))
                for (auto id : node.mapped())
                    stack.push_back(key(id));
        }
        if (count - adjacent.size() != liningPositions)
            throw std::runtime_error("Inner lip contour changed");
        std::ranges::sort(ids);
        ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
        for (unsigned id : ids) {
            auto p = key(id);
            portrait.push_back({id, adjacent.contains(p) ? 0.f : std::max(0.f, lipCut - p[2])});
        }
    }

  public:
    FeatureNormals(engine::render::Scene& scene, const rig::Performer& her) {
        using namespace studio;
        const auto& actor = her.actor;
        const auto& rig = actor.rig;
        const auto& bindings = rig.bindings;
        for (unsigned side : {0, 1}) {
            auto& lens = lenses[side];
            lens.bone = unsigned(rig.bone(side ? "eye_R" : "eye_L"));
            const auto bind = std::ranges::find(bindings, lens.bone, &engine::animation::Binding::bone);
            if (bind == bindings.end())
                throw std::runtime_error("Missing optical joint");
            lens.fromBind = glm::mat3(bind->inverseBind);
        }
        std::vector<unsigned> skin, crowns;
        std::vector<bool> seen(rig.vertices.size());
        for (unsigned d = actor.firstDraw; d < actor.firstDraw + actor.drawCount; ++d) {
            const auto& draw = scene.draws[d];
            const auto& name = scene.materials[draw.material].name;
            if (name == "portrait") {
                if (scene.materials[draw.material].normal >= 0)
                    throw std::runtime_error("The lining requires a colour-only portrait atlas");
                const auto start = scene.indices.begin() + draw.firstIndex;
                skin.insert(skin.end(), start, start + draw.indexCount);
            }
            if (name == "Enamel") {
                const auto start = scene.indices.begin() + draw.firstIndex;
                crowns.insert(crowns.end(), start, start + draw.indexCount);
            }
            if (name != "Iris" && name != "Tongue")
                continue;
            for (unsigned i = draw.firstIndex; i < draw.firstIndex + draw.indexCount; ++i) {
                const auto id = scene.indices[i];
                if (id - actor.firstVertex >= seen.size())
                    throw std::runtime_error("Feature attributes require the source mesh before subdivision");
                if (seen[id - actor.firstVertex])
                    continue;
                seen[id - actor.firstVertex] = true;
                auto p = scene.vertices[id].position;
                if (name != "Iris") {
                    tongue.push_back(id);
                    continue;
                }
                const bool right = p.x < 0;
                p -= eyeCentre * glm::vec3(right ? -1 : 1, 1, 1);
                // z = rz sqrt(1 - x²/rx² - y²/ry²) + h (1 - r²/a²)
                if (!(glm::length(glm::vec2(p)) < cornealRadius))
                    throw std::runtime_error("Iris extends past the lens");
                glm::vec2 q = glm::vec2(p) / glm::vec2(globeRadii);
                float z = std::sqrt(1 - glm::dot(q, q));
                const auto slope = globeRadii.z * q / (glm::vec2(globeRadii) * z) +
                                   glm::vec2(p) * (2 * cornealRise / (cornealRadius * cornealRadius));
                lenses[right].points.push_back({id, glm::normalize(glm::vec3(slope, 1)), glm::vec2(p)});
            }
        }
        lining(scene, skin);
        arch(scene, crowns);
        for (const auto& lens : lenses)
            if (lens.points.empty())
                throw std::runtime_error("No iris surface");
        iris::prepare(scene, her);
    }
    glm::vec3 gaze(const rig::Performer& her) const {
        glm::vec3 axis(0);
        for (const auto& lens : lenses) {
            const auto rotation = glm::mat3(her.player.joints()[lens.bone]) * lens.fromBind;
            axis += rotation[2];
        }
        return glm::normalize(axis);
    }
    void update(engine::render::Scene& scene, const rig::Performer& her, glm::vec3 eye, float opening) const {
        // No portrait normal map. Positive tangent W stores oral depth,
        // then the lid pass uses the negative range for the liner falloff.
        for (const auto& point : portrait)
            scene.vertices[point.id].tangent.w = point.depth;
        // Both surfaces are untextured. Keep the depth in U. V follows
        // the tooth from tip to neck, or stores absolute rest Y on the tongue.
        for (const auto& point : enamel) {
            auto& vertex = scene.vertices[point.id];
            vertex.uv = point.uv;
            vertex.tangent.w = point.central;
        }
        for (auto id : tongue) {
            const auto p = her.actor.rig.vertices[id - her.actor.firstVertex].position;
            scene.vertices[id].uv = {p.z, p.y};
        }
        for (const auto& lens : lenses) {
            const auto rotation = glm::mat3(her.player.joints()[lens.bone]) * lens.fromBind;
            const auto inverse = glm::transpose(rotation);
            for (const auto& point : lens.points) {
                auto& vertex = scene.vertices[point.id];
                vertex.normal = rotation * point.normal;
                vertex.tangent = glm::vec4(rotation[2], 1);
                const auto view = inverse * glm::normalize(eye - vertex.position);
                const auto p = iris::through(point.location, point.normal, view);
                vertex.uv = iris::tile(iris::focus(p, opening), &lens == &lenses[1]);
            }
        }
    }
};
} // namespace hmh
