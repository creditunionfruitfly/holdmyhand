#include "trace.hpp"
#include "core/simulation.hpp"
#include <numeric>
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace hmh::gi {
namespace {
constexpr auto pi = std::numbers::pi_v<float>;
constexpr float invPi = 1.f / pi;
float power(vec3 emission) {
    return glm::dot(emission, vec3(transport::red, transport::green, transport::blue));
}
vec3 unitNormal(const Triangle& t) {
    return glm::normalize(glm::cross(t.b - t.a, t.c - t.a));
}

// R2 recurrence. Use a different irrational rotation of the point set per
// bounce, keeping the same sequence at neighbouring probes.
glm::vec2 r2(unsigned sample, unsigned stream) {
    static const auto shuffle = [] {
        std::array<std::array<unsigned, transport::paths>, 3 * transport::bounces> perm{};
        Sfc32 rng(config::seed);
        for (auto& row : perm) {
            std::iota(row.begin(), row.end(), 0u);
            for (unsigned i = unsigned(row.size()); i > 1; --i)
                std::swap(row[i - 1], row[rng.next() % i]);
        }
        return perm;
    }();
    // Permute inside each complete R2 block, never between probes.
    const double s =
        sample - sample % transport::paths + shuffle[stream % shuffle.size()][sample % transport::paths] + .5;
    const double phase = stream + .5;
    const double g = 1. / transport::plastic;
    const auto r =
        glm::fract(glm::dvec2(s * g + phase * std::numbers::sqrt2, s * g * g + phase * std::numbers::sqrt3));
    return glm::min(glm::vec2(r), glm::vec2(std::nextafter(1.f, 0.f)));
}
vec3 cosine(vec3 n, glm::vec2 uv) {
    const vec3 axis = std::abs(n.x) < std::abs(n.y) ? vec3(1, 0, 0) : vec3(0, 1, 0);
    const vec3 t = glm::normalize(glm::cross(n, axis));
    const float a = uv.x * 2 * pi;
    return std::sqrt(uv.y) * (std::cos(a) * t + std::sin(a) * glm::cross(n, t)) + std::sqrt(1 - uv.y) * n;
}
} // namespace

const Bundle& directions() {
    static const Bundle rays = [] {
        Bundle result{};
        for (unsigned i = 0; i < result.size(); ++i) {
            const double y = 1 - 2 * (i + .5) / result.size();
            const double r = std::sqrt(1 - y * y);
            const double a = std::numbers::pi * (3 - std::sqrt(5.)) * i;
            result[i] = vec3(r * std::cos(a), y, r * std::sin(a));
        }
        return result;
    }();
    return rays;
}

Tracer::Tracer(std::vector<Triangle> scene, Lighting lighting, Cutouts masks)
    : geometry(std::move(scene), std::move(masks)), light(std::move(lighting)) {
    if (!(glm::length(light.sun) > 0 && std::isfinite(glm::length(light.sun))) || !light.sky ||
        !glm::all(glm::greaterThanEqual(light.lux, vec3(0))) ||
        !glm::all(glm::lessThan(light.lux, vec3(infinity))))
        throw std::invalid_argument("Invalid light rig");
    light.sun = glm::normalize(light.sun);
    Index id = 0;
    for (const auto& t : geometry.triangles()) {
        for (unsigned c = 0; c < 3; ++c) {
            if (!(t.reflectance[c] >= 0 && t.reflectance[c] <= 1 && t.emission[c] >= 0 &&
                  t.emission[c] < infinity))
                throw std::invalid_argument("Invalid diffuse surface");
        }
        const double weight = power(t.emission) * glm::length(glm::cross(t.b - t.a, t.c - t.a)) * .5;
        if (weight > 0 && t.mask != ~Index{})
            throw std::invalid_argument("Emitter sampling requires an opaque triangle");
        if (weight > 0) {
            total += weight;
            lamps.push_back({id, total});
        }
        ++id;
    }
}

// Balance heuristic in area measure, paired with the cosine ray below.
vec3 Tracer::sampleLight(vec3 p, vec3 n, unsigned sample, unsigned bounce) const {
    if (lamps.empty())
        return {};
    const auto uv = r2(sample, 3 * bounce + 1);
    const auto lamp = std::ranges::lower_bound(lamps, uv.x * total, {}, &Lamp::cumulative);
    const auto& t = geometry.triangles()[lamp->id];
    const float s = std::sqrt(uv.y), v = r2(sample, 3 * bounce + 2).x;
    const auto delta = (1 - s) * t.a + s * glm::mix(t.b, t.c, v) - p;
    const float r = glm::length(delta);
    if (r <= transport::offset || glm::dot(n, delta) <= 0)
        return {};
    const vec3 d = delta / r;
    const float pdf = glm::dot(n, d) * std::abs(glm::dot(unitNormal(t), d)) * invPi / (r * r);
    if (geometry.blocked(p, d, r - transport::offset))
        return {};
    return t.emission * (pdf / (pdf + float(power(t.emission) / total)));
}

vec3 Tracer::radiance(vec3 p, vec3 d, unsigned sample, unsigned bounces) const {
    vec3 value(0), weight(1);
    float previousCosine = 0;
    for (unsigned step = 0;; ++step) {
        const auto hit = geometry.intersect(p, d);
        if (!hit) {
            if (step && light.diffuseSky && previousCosine > 0)
                return value + weight * light.diffuseSky(d, pi / (transport::paths * previousCosine));
            return value + weight * light.sky(d);
        }
        const auto& t = geometry.triangles()[hit.index];
        vec3 n = unitNormal(t);
        const float facing = glm::dot(n, -d);
        if (facing < 0)
            n = -n;
        if (power(t.emission) > 0) {
            const float pdf = previousCosine * std::abs(facing) * invPi / (hit.t * hit.t);
            const float lightPdf = float(power(t.emission) / total);
            value += weight * t.emission * (step ? pdf / (pdf + lightPdf) : 1);
        }
        if (step == bounces || t.reflectance == vec3(0))
            return value;
        p += d * hit.t + n * transport::offset;
        weight *= t.reflectance;
        const float f = glm::dot(n, light.sun);
        if (f > 0 && !geometry.blocked(p, light.sun))
            value += weight * light.lux * (f * invPi);
        value += weight * sampleLight(p, n, sample, step);
        d = cosine(n, r2(sample, 3 * step));
        previousCosine = std::max(0.f, glm::dot(n, d));
    }
}

Bundle Tracer::trace(vec3 point) const {
    Bundle rays;
    for (unsigned i = 0; i < rays.size(); ++i)
        rays[i] = radiance(point, directions()[i], i);
    return rays;
}
} // namespace hmh::gi
