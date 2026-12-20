#include "contact.hpp"
#include <algorithm>
#include <cmath>

namespace hmh {
using namespace engine::render;
using namespace studio;
using glm::vec3;
namespace {
// Sample the same tent on injection and lookup. The optical volume can
// translate continuously with the head without snapping to the world grid.
template <int side, typename F> void tent(vec3 p, F apply) {
    if (!(p.x >= 0 && p.y >= 0 && p.z >= 0 && p.x < side - 1 && p.y < side - 1 && p.z < side - 1))
        return;
    const glm::ivec3 a(p);
    const vec3 t = p - vec3(a);
    const int i = (a.z * side + a.y) * side + a.x;
    const auto row = [&](int j, float w) {
        apply(j, w * (1 - t.x));
        apply(j + 1, w * t.x);
    };
    row(i, (1 - t.z) * (1 - t.y));
    row(i + side, (1 - t.z) * t.y);
    row(i + side * side, t.z * (1 - t.y));
    row(i + side * (side + 1), t.z * t.y);
}
// The projected area of a sphere above the tangent plane relative to
// the hemisphere. Fade the centre cosine across its angular radius.
float visible(vec3 p, vec3 n, vec3 centre, float radius) {
    const auto to = centre - p;
    const float inverse = 1 / std::sqrt(std::max(glm::dot(to, to), radius * radius));
    const float aperture = radius * inverse;
    const float c = glm::dot(n, to) * inverse;
    const float q = std::clamp(c + aperture, 0.f, 2 * aperture);
    const float cosine = q * q / (4 * aperture) + std::max(0.f, c - aperture);
    return 1 - aperture * aperture * cosine;
}
} // namespace

ContactLight::ContactLight(const Scene& scene, const rig::Performer& her) : density(side * side * side) {
    const auto& actor = her.actor;
    std::vector<bool> seen(actor.rig.vertices.size());
    for (unsigned d = actor.firstDraw; d < actor.firstDraw + actor.drawCount; ++d) {
        const auto& draw = scene.draws[d];
        const auto& name = scene.materials[draw.material].name;
        if (name != "portrait" && !name.starts_with("Poplin"))
            continue;
        for (unsigned j = draw.firstIndex; j < draw.firstIndex + draw.indexCount; ++j) {
            const auto id = scene.indices[j];
            if (!seen.at(id - actor.firstVertex))
                receivers.push_back(id);
            seen[id - actor.firstVertex] = true;
        }
    }
    std::ranges::sort(receivers);
}

void ContactLight::deposit(vec3 p, float area) {
    tent<side>((p - origin) / pitch, [&](int i, float w) { density[i] += area * w; });
}
float ContactLight::sample(vec3 p) const {
    float result = 0;
    tent<side>((p - origin) / pitch, [&](int i, float w) { result += density[i] * w; });
    return result;
}

void ContactLight::cover(Scene& scene, const hair::Guides& guides) {
    using namespace hair;
    const auto place = [&](vec3 p) { return vec3(guides.scalp() * glm::vec4(p, 1)); };
    const auto& head = cfg::colliders[0];
    const vec3 chin = place(jawCentre);
    const vec3 centre = place(head.a);
    origin = centre - vec3(pitch * side * .5f, pitch * side - head.radius * 2, pitch * side * .5f);
    std::ranges::fill(density, 0.f);
    // Projected ribbon area per cell. Each guide represents its share of
    // the final strands regardless of render strip density or camera facing.
    const float scale = 2 * filamentRadius * cfg::strands / (pitch * pitch * guides.size());
    for (unsigned i = 0; i < guides.size(); ++i) {
        auto a = guides.point(i, 0);
        for (unsigned j = 1; j < cfg::points; ++j) {
            const auto b = guides.point(i, j);
            deposit((a + b) * .5f, glm::length(b - a) * scale);
            a = b;
        }
    }
    for (auto id : receivers) {
        auto& v = scene.vertices[id];
        const auto p = v.position, n = v.normal;
        const float body = std::min(visible(p, n, centre, head.radius), visible(p, n, chin, jawRadius));
        const float cover = sample(p + n * (pitch * .5f)) + sample(p + n * (pitch * 1.5f));
        const float reach = body / (1 + cover * .5f);
        const unsigned ambient = unsigned(std::clamp(reach, 0.f, 1.f) * 255 + .5f);
        v.color.w = float((unsigned(v.color.w) & 255u) | (ambient << 8));
    }
}

// Direct light waits for the four-layer shadow. The view-independent
// hemisphere above can be integrated as soon as the skin is available.
void ContactLight::beam(Scene& scene, const hair::Opacity& light) {
    for (auto id : receivers) {
        auto& v = scene.vertices[id];
        const float beam = light.sunlight(v.position);
        const unsigned direct = unsigned(std::clamp(beam, 0.f, 1.f) * 255 + .5f);
        v.color.w = float(unsigned(v.color.w) | (direct << 16));
    }
}
} // namespace hmh
