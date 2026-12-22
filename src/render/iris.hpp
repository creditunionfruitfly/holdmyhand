#pragma once
#include "lookdev.hpp"
#include "gi/grids.hpp"
#include "rig/performance.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>
#include <vector>

namespace hmh::iris {
using glm::vec2;
using glm::vec3;
// Resolve at least two samples per radial spoke around the coloured disc.
// Pad to the radius of the corneal cap, then to a full power-of-two tile.
inline constexpr unsigned size =
    std::bit_ceil(1u + unsigned(2 * studio::irisSpokes * studio::cornealRadius /
                                (std::numbers::pi_v<float> * studio::irisRadius)));

inline vec2 tile(vec2 p, bool right) {
    const vec2 uv = .5f + p * (.5f / studio::cornealRadius);
    return {(uv.x + float(right)) * .5f, uv.y};
}

inline vec2 through(vec2 p, vec3 normal, vec3 view) {
    using namespace studio;
    // Snell's law, from the air into the clear layer above the curved
    // pigment. Stop at the local tangent plane and stay within the limbus.
    const vec3 ray = glm::refract(-view, normal, 1.f / eyeIOR);
    const float h = cornealRise * (1 - glm::dot(p, p) / (cornealRadius * cornealRadius));
    const float cosIncident = glm::dot(view, normal);
    if (cosIncident <= 0)
        return p;
    const auto q = p + vec2(ray) * (h * normal.z / -glm::dot(ray, normal));
    return q * (irisRadius / std::max(irisRadius, glm::length(q)));
}

float diameter(float ratio);
vec2 focus(vec2 p, float opening);
class Adaptation {
    std::vector<float> byFrame;

  public:
    explicit Adaptation(const gi::grid::Environment& field,bool journey=false,bool desert=false,bool city=false,bool coast=false,bool inland=false,bool river=false,bool ice=false);
    float at(double tick) const;
};

void prepare(engine::render::Scene& scene, const rig::Performer& her);
} // namespace hmh::iris
