#pragma once
#include "trace.hpp"
#include <engine/render/scene.hpp>

namespace hmh::gi {
vec3 sunlight();
// Linear RGB. The display sky keeps the solar disc. Scattering separates it
// into a directional emitter so that an escaped ray cannot count it again.
struct Hemisphere {
    unsigned width{}, height{};
    std::vector<vec3> pixels;
    Hemisphere() = default;
    explicit Hemisphere(const engine::render::Texture& source);
    vec3 sample(vec3 ray) const;
    Hemisphere reduce() const;
    Lighting split() &&;
};
struct SolarDisc {
    struct Sample {
        unsigned index;
        vec3 direction, weight;
    };
    std::vector<Sample> samples;
    explicit SolarDisc(const Hemisphere& source);
    vec3 visible(const Bvh& scene, vec3 p) const;
};
Tracer daylight(const engine::render::Scene& scene, const engine::render::Texture& sky,
                std::vector<std::uint8_t> coverage);
} // namespace hmh::gi
