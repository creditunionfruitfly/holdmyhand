#include "day.hpp"
#include "daylight.hpp"
#include <glm/packing.hpp>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <numbers>
#include <stdexcept>

namespace hmh::gi {
using namespace day;
namespace r = engine::render;
constexpr float pi = std::numbers::pi_v<float>;

vec3 sunlight() {
    const auto a = glm::radians(azimuth), e = glm::radians(elevation);
    return {std::sin(a) * std::cos(e), std::sin(e), -std::cos(a) * std::cos(e)};
}

Hemisphere::Hemisphere(const r::Texture& map) : width(map.width), height(map.height) {
    const auto count = std::size_t(width) * height;
    if (map.format != r::Format::rgba16f || !count || count > map.bytes.size() / 8)
        throw std::invalid_argument("Incomplete HDR hemisphere");
    pixels.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        std::uint16_t rgba[4];
        std::memcpy(rgba, map.bytes.data() + i * sizeof(rgba), sizeof(rgba));
        vec3 p;
        for (int j = 0; j < 3; ++j)
            p[j] = glm::unpackHalf2x16(rgba[j]).x * skyRange;
        pixels.push_back(p);
    }
}

vec3 Hemisphere::sample(vec3 ray) const {
    const float u = glm::fract((std::atan2(ray.x, -ray.z) + glm::radians(meridian - azimuth)) / (2 * pi));
    const float v = 2 * std::acos(std::clamp(ray.y, 0.f, 1.f)) / pi;
    const float x = width * u - .5f;
    const float y = std::clamp(height * v - .5f, 0.f, float(height - 1));
    const auto a = unsigned(int(std::floor(x)) + int(width)) % width, b = (a + 1) % width;
    const auto row = [&](unsigned j) {
        return glm::mix(pixels[j * width + a], pixels[j * width + b], glm::fract(x));
    };
    return glm::mix(row(unsigned(y)), row(std::min(unsigned(y) + 1, height - 1)), glm::fract(y));
}

// Integrate lat-long texels by solid angle. A diffuse path covers a patch
// of sky, even when its last direction grazes the brightest solar fringe.
Hemisphere Hemisphere::reduce() const {
    if (width % 2 || height % 2)
        throw std::invalid_argument("Expected even sky dimensions");
    Hemisphere out;
    out.width = width / 2;
    out.height = height / 2;
    out.pixels.reserve(std::size_t(out.width) * out.height);
    const double step = 2 * std::numbers::pi / width;
    for (unsigned y = 0; y < height; y += 2) {
        const double top = std::cos(y * step);
        const auto share = float((top - std::cos((y + 1) * step)) / (top - std::cos((y + 2) * step)));
        for (unsigned x = 0; x < width; x += 2) {
            unsigned i = y * width + x;
            out.pixels.push_back(
                .5f * glm::mix(pixels[i + width] + pixels[i + width + 1], pixels[i] + pixels[i + 1], share));
        }
    }
    return out;
}

SolarDisc::SolarDisc(const Hemisphere& source) {
    const double elevation = glm::radians(double(day::elevation));
    const double limit = std::cos(glm::radians(double(day::exclusion)));
    const double step = 2 * std::numbers::pi / source.width;
    const double meridian = glm::radians(double(day::meridian));
    vec3 total{};
    for (unsigned y = 0; y < source.height; ++y) {
        const double theta = (y + .5) * step;
        const double radius = std::sin(theta);
        const double h = std::cos(theta);
        if (std::abs(h - std::sin(elevation)) > glm::radians(day::exclusion))
            continue;
        for (unsigned x = 0; x < source.width; ++x) {
            // Select texels in the EXR's frame. Turning the sky cannot
            // change membership through rounding at the cap boundary.
            const double b = (x + .5) * step - meridian;
            if (h * std::sin(elevation) + radius * std::cos(elevation) * std::cos(b) <= limit)
                continue;
            const double a = b + glm::radians(double(day::azimuth));
            const vec3 d(radius * std::sin(a), h, -radius * std::cos(a));
            auto w = source.pixels[x + y * source.width] * float(radius);
            samples.push_back({x + y * source.width, d, w});
            total += w;
        }
    }
    if (glm::any(glm::lessThanEqual(total, vec3(0))))
        throw std::runtime_error("Empty solar disc");
    for (auto& s : samples)
        s.weight /= total;
}
vec3 SolarDisc::visible(const Bvh& scene, vec3 p) const {
    vec3 open{};
    for (auto s : samples)
        if (!scene.blocked(p, s.direction))
            open += s.weight;
    return glm::min(open, vec3(1));
}

Lighting Hemisphere::split() && {
    const auto sun = sunlight();
    const float cutoff = std::cos(glm::radians(exclusion));
    const float step = 2 * pi / width;
    // Remove the exact texels used by the separate emitter before filtering.
    const SolarDisc disc(*this);
    for (const auto& s : disc.samples)
        pixels[s.index] = vec3(0);
    std::vector<Hemisphere> mips;
    // Minimum footprint is pi / paths. Retain its two bracketing levels
    // and all coarser ones for grazing rays.
    float area = step * step;
    auto next = reduce();
    area *= 4;
    while (next.height > 1 && area * 4 <= pi / transport::paths) {
        next = next.reduce();
        area *= 4;
    }
    mips.push_back(std::move(next));
    while (mips.back().height > 1)
        mips.push_back(mips.back().reduce());
    return {sun, direct,
            [sun, cutoff, sky = std::move(*this)](vec3 d) {
                return d.y < 0 || glm::dot(d, sun) > cutoff ? vec3(0) : sky.sample(d);
            },
            [area, levels = std::move(mips)](vec3 d, float solidAngle) {
                if (d.y < 0)
                    return vec3(0);
                const float level =
                    std::clamp(.5f * std::log2(solidAngle / area), 0.f, float(levels.size() - 1));
                const unsigned low = unsigned(level);
                auto a = levels[low].sample(d);
                if (low + 1 == levels.size())
                    return a;
                return glm::mix(a, levels[low + 1].sample(d), level - low);
            }};
}

Tracer daylight(const r::Scene& scene, const r::Texture& sky, std::vector<std::uint8_t> coverage) {
    Cutouts masks;
    masks.covered = std::move(coverage);
    std::vector<Triangle> triangles;
    for (const auto& d : scene.draws) {
        const auto& node = scene.nodes[d.node];
        const auto& m = scene.materials[d.material];
        if (node.name.starts_with("Pass-") || node.name.starts_with("Line-") || m.name == "Heavens")
            continue;
        vec3 tint = vec3(m.base) * (1 - m.metallic);
        if (m.albedo >= 0) {
            const auto& image = scene.textures.at(m.albedo);
            const auto colour = std::ranges::find(mean, image.name, &Paint::name);
            if (colour == std::end(mean))
                throw std::runtime_error("Unmeasured reflector " + image.name);
            tint *= colour->colour;
            if (m.cutoff > 0) {
                if (image.name != "Foliage" || image.width != image.height)
                    throw std::runtime_error("Unknown cutout");
                masks.side = image.width;
            }
        }
        auto point = [&](const r::Vertex& v) { return vec3(node.world * glm::vec4(v.position, 1)); };
        for (auto i = d.firstIndex; i < d.firstIndex + d.indexCount; i += 3) {
            const auto& a = scene.vertices[scene.indices[i]];
            const auto& b = scene.vertices[scene.indices[i + 1]];
            const auto& c = scene.vertices[scene.indices[i + 2]];
            const vec3 rho = tint * vec3(a.color + b.color + c.color) / 3.f;
            auto& t = triangles.emplace_back(Triangle{point(a), point(b), point(c), rho, m.emissive});
            if (m.cutoff > 0) {
                t.mask = Index(masks.uv.size());
                masks.uv.push_back({a.uv, b.uv, c.uv});
            }
        }
    }
    return Tracer(std::move(triangles), Hemisphere(sky).split(), std::move(masks));
}
} // namespace hmh::gi
