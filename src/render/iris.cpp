#include "iris.hpp"
#include <glm/packing.hpp>
#include <cstring>
#include <stdexcept>

namespace hmh::iris {
using namespace engine::render;
namespace {
constexpr unsigned fine = size * 2;
float det(vec2 a, vec2 b) {
    return a.x * b.y - a.y * b.x;
}
struct Sample {
    vec2 point;
    vec3 colour;
};

// Rasterise the artist's rings once. Keep the contrast of the collarette
// and the original gradient under the upper lid down to the smallest mip.
void paint(std::vector<vec3>& pixels, Sample a, Sample b, Sample c) {
    const vec2 u = b.point - a.point, v = c.point - a.point;
    const float area = det(u, v);
    if (area == 0)
        return;
    const auto low = glm::floor(glm::min(a.point, glm::min(b.point, c.point)));
    const auto high = glm::ceil(glm::max(a.point, glm::max(b.point, c.point)));
    for (unsigned y = unsigned(low.y); y < unsigned(high.y); ++y)
        for (unsigned x = unsigned(low.x); x < unsigned(high.x); ++x) {
            const auto p = vec2(x, y) + .5f - a.point;
            const float r = det(p, v) / area, s = det(u, p) / area;
            if (r >= 0 && s >= 0 && r + s <= 1)
                pixels[y * 2 * fine + x] = a.colour * (1 - r - s) + b.colour * r + c.colour * s;
        }
}

Texture mipChain(std::vector<vec3> pixels) {
    Texture t{"Iris pigment", size * 2, size, 0, Format::rgba16f, {}};
    unsigned w = fine * 2, h = fine;
    do {
        unsigned dest = 0;
        const unsigned row = h > 1 ? w : 0;
        for (unsigned y = 0; y < h; y += 2)
            for (unsigned x = 0; x < w; x += 2) {
                const unsigned k = w * y + x;
                const auto p = (pixels[k] + pixels[k + 1] + pixels[k + row] + pixels[k + row + 1]) * .25f;
                pixels[dest++] = p;
                const std::uint32_t rgba[]{glm::packHalf2x16({p.r, p.g}), glm::packHalf2x16({p.b, 1})};
                const auto start = t.bytes.size();
                t.bytes.resize(start + sizeof(rgba));
                std::memcpy(t.bytes.data() + start, rgba, sizeof(rgba));
            }
        ++t.levels;
        w /= 2;
        h = std::max(1u, h / 2);
    } while (w > 1);
    return t;
}
} // namespace

void prepare(Scene& scene, const rig::Performer& her) {
    const auto& actor = her.actor;
    const auto vertex = [&](unsigned i) {
        const auto& v = actor.rig.vertices.at(scene.indices.at(i) - actor.firstVertex);
        const bool right = v.position.x < 0;
        const vec2 p = vec2(v.position) - vec2(studio::eyeCentre) * vec2(right ? -1 : 1, 1);
        if (!(glm::length(p) < studio::cornealRadius))
            throw std::runtime_error("Iris beyond the optical cap");
        return Sample{tile(p, right) * vec2(2 * fine, fine), vec3(v.color)};
    };
    std::vector<vec3> pixels(2 * fine * fine, vec3(0));
    const auto index = int(scene.textures.size());
    for (unsigned i = actor.firstDraw; i < actor.firstDraw + actor.drawCount; ++i) {
        const auto& d = scene.draws.at(i);
        auto& m = scene.materials.at(d.material);
        if (m.name != "Iris")
            continue;
        if (d.indexCount % 3 || (m.albedo >= 0 && m.albedo != index))
            throw std::runtime_error("Unexpected iris material or geometry");
        for (auto j = d.firstIndex; j < d.firstIndex + d.indexCount; j += 3)
            paint(pixels, vertex(j), vertex(j + 1), vertex(j + 2));
        m.albedo = index;
    }
    scene.textures.push_back(mipChain(std::move(pixels)));
}
namespace {
float luminance(vec3 p) {
    using namespace gi::transport;
    return float(p.x * red + p.y * green + p.z * blue);
}
float ambient(const gi::grid::Environment& field, vec3 at) {
    using namespace gi::grid;
    vec3 r = glm::clamp((at - start) / stepMetres, vec3(0), vec3(nx - 1, ny - 1, nz - 1));
    const auto a = glm::min(glm::uvec3(r), glm::uvec3(nx - 2, ny - 2, nz - 2));
    const auto f = r - vec3(a);
    // L0 is the spherical mean of the cosine-convolved incident field.
    // It excludes the sun. A change in gaze cannot pump the exposure.
    const auto row = [&](unsigned y, unsigned z) {
        return glm::mix(gi::grid::read(field, a.x, y, z)[0], gi::grid::read(field, a.x + 1, y, z)[0], f.x);
    };
    const auto plane = [&](unsigned z) { return glm::mix(row(a.y, z), row(a.y + 1, z), f.y); };
    return luminance(glm::mix(plane(a.z), plane(a.z + 1), f.z)) / std::numbers::pi_v<float>;
}
} // namespace

float diameter(float ratio) {
    using namespace studio::pupil;
    // With fixed field area, divide the Stanley-Davies equation by
    // the value at rest to eliminate the unknown absolute luminance.
    const float k = (dark - rest) / (rest - bright);
    const float q = k * std::pow(std::max(ratio, 0.f), exponent);
    return bright + (dark - bright) / (1 + q);
}
vec2 focus(vec2 p, float opening) {
    // Move the collarette with the pupil. The dark outer rim stays put.
    const float outer = studio::irisRadius;
    const float r = glm::length(p), inner = opening * .5f, bind = studio::pupil::rest * .5f;
    if (r <= inner)
        return p * (bind / inner);
    return p * (glm::mix(bind, outer, (r - inner) / (outer - inner)) / r);
}
Adaptation::Adaptation(const gi::grid::Environment& field) {
    using namespace studio::pupil;
    if (field.rgba16f.empty()) {
        byFrame.fill(rest);
        return;
    }
    const float reference = luminance(skyColour) * skyIntensity;
    constexpr int lag = int(onset * config::hz + .5f);
    constexpr int end = int(minimum * config::hz + .5f);
    constexpr float openingStep = (dark - bright) / (recovery * config::hz);
    static_assert(lag >= 0 && end > lag && dark < 2 * studio::irisRadius && bright > 0 && bright < rest &&
                  rest < dark);
    // Integrate on the authored timeline before releasing the CPU atlas.
    // This is an optical cue only, independent of the runtime frame rate.
    std::array<float, config::lastFrame + 1> target{};
    for (int i = 0; i < int(target.size()); ++i) {
        const auto [lane, metres] = rig::course(i);
        const auto flux = ambient(field, {-float(lane), studio::eyeCentre.y, float(metres + config::link)});
        target[i] = diameter(flux / reference);
        float total = 0;
        for (int delay = lag; delay <= end; ++delay)
            total += target[std::max(i - delay, 0)];
        const float average = total / (end - lag + 1);
        byFrame[i] = i ? std::min(average, byFrame[i - 1] + openingStep) : target[0];
    }
}
float Adaptation::at(double tick) const {
    const double t = std::clamp(tick, 0., double(config::lastFrame));
    const auto k = std::min(unsigned(t), config::lastFrame - 1);
    return glm::mix(byFrame[k], byFrame[k + 1], float(t - k));
}
} // namespace hmh::iris
