#pragma once
#include "bvh.hpp"
#include "transport-config.hpp"
#include <array>
#include <functional>

namespace hmh::gi {
// Sky and two-sided mesh emission in cd/m², directional illuminance in lux.
// The sun is separate. The sky callback must exclude its disc.
struct Lighting {
    vec3 sun{0, 1, 0}, lux{};
    std::function<vec3(vec3)> sky;
    std::function<vec3(vec3, float)> diffuseSky{}; // direction and solid angle per sample
};
using Bundle = std::array<vec3, transport::paths>;
const Bundle& directions();

class Tracer {
    struct Lamp {
        Index id;
        double cumulative;
    };
    Bvh geometry;
    Lighting light;
    std::vector<Lamp> lamps;
    double total = 0;
    vec3 sampleLight(vec3 point, vec3 normal, unsigned sample, unsigned bounce) const;

  public:
    Tracer(std::vector<Triangle> scene, Lighting lighting, Cutouts masks = {});
    const Bvh& surfaces() const { return geometry; }
    vec3 radiance(vec3 point, vec3 dir, unsigned sample, unsigned bounces = transport::bounces) const;
    Bundle trace(vec3 point) const;
};

// Cosine-convolved real SH in polynomial order 1, x, y, z, xy, yz, zx,
// x²−y², 3z²−1. Each RGB coefficient has units of lux.
using Probe = std::array<vec3, (transport::order + 1) * (transport::order + 1)>;
Probe project(const Bundle& rays);
float dering(Probe& probe);
vec3 evaluate(const Probe& probe, vec3 normal);
} // namespace hmh::gi
