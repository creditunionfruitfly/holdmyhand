#pragma once
#include "rig/performance.hpp"
#include "lookdev.hpp"
#include <algorithm>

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
        };
        std::vector<Point> points;
    };
    Lens lenses[2];
    std::vector<unsigned> oral;

  public:
    FeatureNormals(const engine::render::Scene& scene, const rig::Performer& her) {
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
        std::vector<bool> seen(rig.vertices.size());
        for (unsigned d = actor.firstDraw; d < actor.firstDraw + actor.drawCount; ++d) {
            const auto& draw = scene.draws[d];
            const auto& name = scene.materials[draw.material].name;
            if (name != "Iris" && name != "Tongue" && name != "Enamel")
                continue;
            for (unsigned i = draw.firstIndex; i < draw.firstIndex + draw.indexCount; ++i) {
                const auto id = scene.indices[i];
                if (id-actor.firstVertex>=seen.size())
                    throw std::runtime_error("Feature attributes require the source mesh before subdivision");
                if (seen[id - actor.firstVertex])
                    continue;
                seen[id - actor.firstVertex] = true;
                auto p = scene.vertices[id].position;
                if (name != "Iris") {
                    oral.push_back(id);
                    continue;
                }
                const bool right = p.x < 0;
                p -= eyeCentre * glm::vec3(right ? -1 : 1, 1, 1);
                // z = rz sqrt(1 - x²/rx² - y²/ry²) + h (1 - r²/a²)
                if (!(glm::length(glm::vec2(p))<cornealRadius))
                    throw std::runtime_error("Iris extends past the lens");
                glm::vec2 q = glm::vec2(p) / glm::vec2(globeRadii);
                float z = std::sqrt(1 - glm::dot(q, q));
                const auto slope = globeRadii.z * q / (glm::vec2(globeRadii) * z) +
                                   glm::vec2(p) * (2 * cornealRise / (cornealRadius * cornealRadius));
                lenses[right].points.push_back({id, glm::normalize(glm::vec3(slope, 1))});
            }
        }
        for (const auto& lens : lenses)
            if (lens.points.empty())
                throw std::runtime_error("No iris surface");
    }
    void update(engine::render::Scene& scene, const rig::Performer& her) const {
        // Neither oral surface has an image map. Store the rest-space depth and height.
        for (auto id : oral) {
            const auto p = her.actor.rig.vertices[id - her.actor.firstVertex].position;
            scene.vertices[id].uv = {p.z, p.y};
        }
        for (const auto& lens : lenses) {
            const auto rotation = glm::mat3(her.player.joints()[lens.bone]) * lens.fromBind;
            for (const auto& point : lens.points)
                scene.vertices[point.id].normal = rotation * point.normal;
        }
    }
};
} // namespace hmh
