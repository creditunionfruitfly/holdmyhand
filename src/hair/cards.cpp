#include "cards.hpp"
#include "lookdev.hpp"
#include "core/simulation.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace hmh::hair {
using namespace studio;
using glm::vec3;
using namespace engine::render;
namespace {
float noise(Sfc32& rng) {
    return float(rng.next()) / float(UINT32_MAX);
}

constexpr float tau = 2 * std::numbers::pi_v<float>;
constexpr unsigned mainPoints = cfg::points + crownPoints * (crownSteps - 1) + collarPoints - crownPoints;
constexpr unsigned subdivisions(unsigned i) {
    return i < crownPoints ? crownSteps : i < collarPoints ? 2u : 1u;
}
// Process four locks at the same distance from the scalp. Keep x,y,z
// separate so dot products never need a horizontal reduction.
using Lane = glm::vec4;
struct Group {
    Lane x, y, z;
    Group(Lane a, Lane b, Lane c) : x(a), y(b), z(c) {}
    Group() = default;
    Group(vec3 p) : x(p.x), y(p.y), z(p.z) {}
    vec3 get(unsigned k) const { return {x[k], y[k], z[k]}; }
    void set(unsigned k, vec3 p) {
        x[k] = p.x;
        y[k] = p.y;
        z[k] = p.z;
    }
    Group operator+(Group b) const { return {x + b.x, y + b.y, z + b.z}; }
    Group operator-(Group b) const { return {x - b.x, y - b.y, z - b.z}; }
    Group operator*(Lane b) const { return {x * b, y * b, z * b}; }
    Group operator*(float b) const { return *this * Lane(b); }
    Group cross(Group b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
    Lane dot(Group b) const { return x * b.x + y * b.y + z * b.z; }
    Group orient(Group ref) const {
        const auto flip = glm::lessThan(dot(ref), Lane(0));
        return {glm::mix(x, -x, flip), glm::mix(y, -y, flip), glm::mix(z, -z, flip)};
    }
    void enclose(Group& lo, Group& hi) const {
        lo = {glm::min(lo.x, x), glm::min(lo.y, y), glm::min(lo.z, z)};
        hi = {glm::max(hi.x, x), glm::max(hi.y, y), glm::max(hi.z, z)};
    }
    Group unit(Group fallback) const {
        const Lane d = dot(*this);
        const auto ok = glm::greaterThan(d, Lane(cfg::epsilon * cfg::epsilon));
        const auto l = glm::sqrt(glm::mix(Lane(1), d, ok));
        return {glm::mix(fallback.x, x / l, ok), glm::mix(fallback.y, y / l, ok),
                glm::mix(fallback.z, z / l, ok)};
    }
};

// Two averages of adjacent pairs remove the alternating zigzag without
// pulling a root off the scalp. At the tips we keep the original endpoint.
Group centreline(Group a, Group b, Group c) {
    return b + (a + c - b * 2.f) * .25f;
}
constexpr unsigned maskWidth = pixels * swatches;
constexpr unsigned maskRows = maskWidth;
static_assert(crownPoints <= collarPoints && collarPoints + 1 < cfg::points && crownSteps > 0 &&
              swatches > 0);

// All locks share the same segmentation. Store only values that are
// independent of draw pose, including pixel-centre UVs and the taper.
struct Section {
    float r, v, support, weight;
    unsigned node;
};
const auto sections = [] {
    std::array<Section, mainPoints + cfg::points> table{};
    unsigned next = 0;
    auto append = [&](float sample, bool loose) {
        const float t = sample / (cfg::points - 1);
        const float start = glm::mix(tipWidth, 1.f, glm::smoothstep(0.f, 1.f, sample));
        const float end = glm::mix(glm::mix(1.f, taper, t), tipWidth, glm::smoothstep(tipStart, 1.f, t));
        const float radius = loose ? midSpread : span * .5f;
        const float support = loose ? 1.f : glm::smoothstep(0.f, float(crownPoints), sample);
        table[next++] = {radius * start * end, (t * (maskRows - 1) + .5f) / maskRows, support,
                         sample - unsigned(sample), unsigned(sample)};
    };
    for (unsigned j = 0; j < cfg::points; ++j) {
        append(float(j), false);
        const unsigned steps = subdivisions(j);
        for (unsigned k = 1; k < steps; ++k)
            append(float(j) + float(k) / steps, false);
    }
    for (unsigned j = 0; j < cfg::points; ++j)
        append(float(j), true);
    return table;
}();

Texture fibres(Sfc32& rng) {
    Texture texture{"Groom filaments", maskWidth, maskRows, 1, Format::srgb8, {}};
    texture.bytes.reserve(maskWidth * maskRows * 4 * 4 / 3);
    texture.bytes.resize(maskWidth * maskRows * 4);
    // Each swatch projects one guide's worth of individual filaments.
    // Stratify across the lock. Siblings share a bend and pigmentation,
    // then cross with independent phase, fine displacement and taper.
    constexpr unsigned count = cfg::strands * cfg::guideStride / cfg::guides;
    constexpr unsigned groups = unsigned(span / midSpread + .5f);
    static_assert(groups > 0 && count >= groups);
    auto signedNoise = [&]() { return 2 * noise(rng) - 1; };
    struct Curl {
        float phase, cycles, colour;
        float wave(float t) const { return std::sin(phase + t * cycles); }
    };
    auto curl = [&]() {
        return Curl{tau * noise(rng), tau * glm::mix(lowWaves, highWaves, noise(rng)), signedNoise()};
    };
    struct Thread {
        Curl fine;
        float x, end, radius;
        float cluster{};
    };
    const float texels = pixels / span;
    for (unsigned slot = 0; slot < swatches; ++slot) {
        std::array<Curl, groups> locks;
        float average = 0;
        for (auto& m : locks) {
            m = curl();
            average += m.colour / groups;
        }
        float variance = 0;
        for (auto& m : locks) {
            m.colour -= average;
            variance += m.colour * m.colour / groups;
        }
        for (auto& m : locks)
            m.colour /= std::sqrt(std::max(cfg::epsilon, variance));
        std::array<Thread, count> strands;
        for (unsigned i = 0; i < count; i++) {
            const float x = ((float(i) + noise(rng)) / count - .5f) * (span - 2 * midSpread);
            strands[i] = {curl(), x, glm::mix(tipStart, 1.f, noise(rng)),
                          filamentRadius * glm::mix(thin, thick, noise(rng))};
        }
        // A group bends together. Give the sub-bundles within that bend
        // independent colour. Use the width of the two-sided fine drift
        // as the distance over which neighbouring fibres are correlated.
        constexpr auto families = unsigned(span / (2 * wiggle) + .5f);
        static_assert(families > groups && families < count);
        constexpr float broad = (2 * wiggle) / midSpread;
        static_assert(broad > 0 && broad < 1);
        for (unsigned i = 0; i < count; ++i) {
            const unsigned family = i * families / count;
            // Draw from the opposite half of the swatch to avoid
            // correlating a thread with its own family. Samples are
            // uniform on [-1, 1], with variance 1/3.
            const unsigned index = (family * count / families + count / 2) % count;
            const float sample = strands[index].fine.colour * std::sqrt(3.f);
            const auto j = i * groups / count;
            strands[i].cluster = contrast * glm::mix(sample, locks[j].colour, broad);
        }
        for (unsigned y = 0; y < maskRows; y++) {
            const float t = (y + .5f) / maskRows;
            const auto colour = glm::mix(root, pigment, glm::smoothstep(0.f, 1 - tipStart, t));
            std::array<float, pixels> tone{}, area{};
            std::array<float, groups> drift{};
            for (unsigned j = 0; j < groups; j++)
                drift[j] = midSpread * locks[j].wave(t * orbit);
            for (unsigned i = 0; i < count; i++) {
                const auto& s = strands[i];
                if (t >= s.end)
                    continue;
                const auto j = i * groups / count;
                const float x = s.x + drift[j] + s.fine.wave(t) * wiggle * (1 + growth * t);
                const float at = (.5f * span + x) * texels;
                const float progress = glm::smoothstep(tipStart * s.end, s.end, t);
                const float half = s.radius * texels * glm::mix(1.f, tipWidth, progress);
                const float value = variation * (s.cluster + s.fine.colour);
                const int begin = std::max(0, int(std::floor(at - half)));
                const int end = std::min(int(pixels), int(std::ceil(at + half)));
                for (int k = begin; k < end; k++) {
                    const float covered = std::min(float(k + 1), at + half) - std::max(float(k), at - half);
                    tone[k] += value * covered;
                    area[k] += covered;
                }
            }
            for (unsigned x = 0; x < pixels; x++) {
                const float u = (x + .5f) / pixels * 2 - 1;
                const float radial = 1 - u * u;
                const float coverage = radial * std::min(area[x], 1.f);
                const float shade = (area[x] > 0 ? tone[x] / area[x] : 0.f) * colour.g;
                const auto c = glm::clamp(colour + shade, vec3(0), vec3(255));
                const unsigned dest = 4 * (slot * pixels + x + y * maskWidth);
                for (unsigned k = 0; k < 3; k++)
                    texture.bytes[dest + k] = std::uint8_t(c[k]);
                texture.bytes[dest + 3] = std::uint8_t(255 * coverage);
            }
        }
    }
    // Coverage is a linear area fraction. Extend pigment under transparent
    // fibres and use RMS as a close approximation for the sRGB average.
    unsigned origin = 0;
    for (unsigned w = maskWidth, h = maskRows; w > 1; w /= 2, h = std::max(1u, h / 2)) {
        auto& bytes = texture.bytes;
        const auto next = unsigned(bytes.size());
        const auto acrossRow = h > 1 ? w : 0u;
        for (unsigned y = 0; y < h; y += 2)
            for (unsigned x = 0; x < w; x += 2)
                for (unsigned c = 0; c < 4; ++c) {
                    float sum = 0, visible = 0, fill = 0;
                    for (unsigned k : {0u, 1u, acrossRow, acrossRow + 1}) {
                        const auto p = origin + (y * w + x + k) * 4;
                        const float a = bytes[p + 3], v = bytes[p + c];
                        visible += a;
                        sum += v * v * a;
                        fill += v;
                    }
                    const float value = c == 3 || visible == 0 ? fill / 4 : std::sqrt(sum / visible);
                    bytes.push_back(std::uint8_t(std::round(value)));
                }
        origin = next;
        ++texture.levels;
    }
    return texture;
}

vec3 direction(vec3 d, vec3 fallback) {
    const float length = glm::dot(d, d);
    return length > cfg::epsilon * cfg::epsilon ? d / std::sqrt(length) : fallback;
}
void strip(Scene& scene, unsigned start, unsigned count) {
    for (unsigned j = 1; j < count; ++j) {
        const unsigned a = start + 2 * (j - 1);
        scene.indices.insert(scene.indices.end(), {a, a + 1, a + 2, a + 1, a + 3, a + 2});
    }
}
} // namespace
Cards::Cards(Scene& scene, const Guides& groom, unsigned headNode)
    : vertex(unsigned(scene.vertices.size())), batch(unsigned(scene.draws.size())), locks(groom.size()) {
    Sfc32 rng(config::seed);
    const int texture = int(scene.textures.size());
    scene.textures.push_back(fibres(rng));
    const auto material = unsigned(scene.materials.size());
    scene.materials.push_back({.name = "Sandy blonde",
                               .base = {vec3(1 + variation), 1},
                               .roughness = roughness,
                               .cutoff = threshold,
                               .albedo = texture,
                               .doubleSided = true,
                               .coat = coat});
    const auto first = unsigned(scene.indices.size());

    unsigned start = vertex;
    for (unsigned i = 0; i < groom.size(); ++i) {
        auto& lock = locks[i];
        const auto p = groom.rest(i)[cfg::points / 2];
        const vec3 wave = p.x * across - p.z * rearward;
        const float tone = glm::dot(dye, vec3(std::sin(wave.x), std::cos(wave.y), std::sin(wave.z)));
        const float gain = 1 - tone + variation * (noise(rng) - .5f);
        const auto tint = std::clamp(gain / (1 + variation), 0.f, 1.f);
        // When wide locks lie in the same plane, a depth crossing cuts an
        // entire band at once. Distribute the roll angles by the golden ratio.
        // Limit the slope to the minor/major ratio of the original ellipse.
        const float slope = depth * std::sin(tau * float(i) / ((std::sqrt(5.f) + 1) * .5f));
        lock.turn = glm::normalize(glm::vec2(1, slope));
        const float spin = noise(rng);
        lock.pigment = unsigned(std::round(tint * 255)) | (unsigned(spin * 4) % 4) << 14;
        const float fly = std::pow(noise(rng), flyawayPower / (cfg::strands / cfg::guides));
        const vec3 phase = tau * vec3(spin, noise(rng), noise(rng));
        const float freq = tau * glm::mix(lowWaves, highWaves, noise(rng));
        for (unsigned j = 0; j < cfg::points; ++j) {
            const float t = float(j) / (cfg::points - 1);
            const float amplitude = midSpread + fly * (fineSpread + tipSpread * t);
            lock.drift[j] =
                glm::sin(phase + t * freq * orbit) * amplitude * glm::smoothstep(0.f, 1 - tipStart, t);
        }
        strip(scene, start, mainPoints);
        start += mainPoints * 2;
        strip(scene, start, cfg::points);
        start += cfg::points * 2;
    }
    for (unsigned i = 0; i < groom.parting().size(); ++i) {
        strip(scene, start, crownSteps + 1);
        start += 2 * (crownSteps + 1);
    }
    count = start - vertex;
    scene.vertices.resize(start);
    scene.draws.push_back({headNode, material, first, unsigned(scene.indices.size() - first), {}, {}});
}

void Cards::update(Scene& scene, const Guides& groom, vec3 eye, vec3 source) {
    auto& draw = scene.draws[batch];
    draw.minimum = draw.maximum = groom.point(0, 0);
    auto next = vertex;
    const auto scalp = vec3(groom.scalp() * glm::vec4(cfg::colliders[0].b, 1));
    const auto orbitFrame = glm::mat3(groom.scalp());
    light.build(groom, scalp, source);
    // The area of scalp represented by each moving lock grows with
    // the sampling stride. Scale both dimensions of that footprint,
    // leaving wisps, temple tufts and the part at their fitted width.
    const auto spread = std::sqrt(float(cfg::guides / cfg::guideStride) / groom.size());
    const auto encode = [](const Lock& lock, bool loose, glm::vec2 visible) {
        // Reciprocal depths are nonnegative. Widen before the half-step
        // so even the closest float below a tie rounds down.
        const unsigned g = (loose ? 32u : 0u) + unsigned(double(31 * visible.y) + .5);
        return float(lock.pigment | g << 8 | unsigned(double(visible.x * 255) + .5) << 16);
    };
    constexpr unsigned lanes = Lane::length();
    Group lo(draw.minimum), hi(draw.maximum);
    constexpr unsigned step = 2 * (mainPoints + cfg::points);
    for (unsigned i = 0; i < groom.size(); i += lanes) {
        // Repeat the final guide when fewer than four remain. Only the
        // valid lanes write geometry, so no extra strip reaches the draw.
        const auto active = std::min<unsigned>(lanes, unsigned(groom.size()) - i);
        std::array<Group, cfg::points> path, fine;
        glm::vec2 visible[lanes][cfg::points];
        Lane rx, ry;
        for (unsigned k = 0; k < lanes; ++k) {
            const auto id = i + std::min(k, active - 1);
            const auto& lock = locks[id];
            rx[k] = lock.turn.x;
            ry[k] = lock.turn.y;
            for (unsigned j = 0; j < cfg::points; ++j) {
                const auto p = groom.point(id, j);
                path[j].set(k, p);
                fine[j].set(k, p + orbitFrame * lock.drift[j]);
                visible[k][j] = light.visibility(id, j);
            }
        }
        Group width(vec3(1, 0, 0));
        const Section* row = sections.data();
        auto destination = next;
        const auto section = [&](Group centre, Group along, bool loose) {
            const auto& s = *row++;
            const auto facing = (Group(eye) - centre).unit(width);
            Group axis = facing;
            if (s.support < 1) {
                Group radial = (centre - scalp).unit(facing).orient(facing);
                axis = radial * (1 - s.support) + facing * s.support;
            }
            Group side = along.cross(axis).unit(width).orient(width);
            width = side;
            auto n = side.cross(along).unit(facing);
            if (!loose) {
                // Fade the roll angle in along the first chord only.
                Lane x = rx, y = ry;
                if (!s.node) {
                    for (unsigned k = 0; k < lanes; ++k) {
                        auto r = glm::normalize(glm::mix(glm::vec2(1, 0), glm::vec2(x[k], y[k]), s.weight));
                        x[k] = r.x;
                        y[k] = r.y;
                    }
                }
                side = width * x + n * y;
                n = n * x - width * y;
            }
            const auto spanVector = side * (loose ? s.r : s.r * spread);
            const auto a = centre - spanVector, b = centre + spanVector;
            // Keep independent lane bounds until all strips have been written.
            a.enclose(lo, hi);
            b.enclose(lo, hi);
            for (unsigned k = 0; k < active; ++k) {
                const auto& lock = locks[i + k];
                const unsigned slot = (i + k + unsigned(loose)) % swatches;
                const auto occlusion = s.weight == 0
                                           ? visible[k][s.node]
                                           : glm::mix(visible[k][s.node], visible[k][s.node + 1], s.weight);
                const float paint = encode(lock, loose, occlusion);
                auto& left = scene.vertices[destination + k * step];
                auto& right = scene.vertices[destination + k * step + 1];
                left = {a.get(k),
                        n.get(k),
                        {(slot * pixels + .5f) / maskWidth, s.v},
                        {side.get(k), 1},
                        {left.position, paint}};
                right = {b.get(k),
                         n.get(k),
                         {((slot + 1) * pixels - .5f) / maskWidth, s.v},
                         {side.get(k), 1},
                         {right.position, paint}};
            }
            destination += 2;
        };
        Group previous = path[0];
        // Hermite segments through the filtered centres with the original
        // guide's centred differences as tangents. The same derivative is
        // used on both sides of every knot down to the collar.
        for (unsigned j = 0; j < cfg::points; ++j) {
            const auto p = path[j], q = path[std::min(cfg::points - 1, j + 1)];
            const auto tangent = (q - previous) * .5f;
            const auto start = j && j + 1 < cfg::points ? centreline(previous, p, q) : p;
            section(start, tangent.unit(vec3(0, -1, 0)), false);
            const unsigned steps = subdivisions(j);
            if (steps > 1) {
                const auto nextControl = path[j + 2];
                const auto end = centreline(p, q, nextControl);
                const auto tail = (nextControl - p) * .5f;
                const auto a = (start - end) * 2.f + tangent + tail,
                           b = (end - start) * 3.f - tangent * 2.f - tail;
                for (unsigned k = 1; k < steps; ++k) {
                    const float t = float(k) / steps;
                    const auto point = start + (tangent + (b + a * t) * t) * t;
                    const auto slope = tangent + (b * 2.f + a * (3.f * t)) * t;
                    section(point, slope.unit(tangent), false);
                }
            }
            previous = p;
        }
        width = vec3(1, 0, 0);
        for (unsigned j = 0; j < cfg::points; ++j) {
            const auto axis = fine[std::min(cfg::points - 1, j + 1)] - fine[j ? j - 1 : 0];
            const auto mid =
                j && j + 1 < cfg::points ? centreline(fine[j - 1], fine[j], fine[j + 1]) : fine[j];
            section(mid, axis.unit(vec3(0, -1, 0)), true);
        }
        next += active * step;
    }
    for (unsigned k = 0; k < lanes; ++k) {
        draw.minimum = glm::min(draw.minimum, lo.get(k));
        draw.maximum = glm::max(draw.maximum, hi.get(k));
    }
    // Short full-density tufts bridge the sparse moving locks at the part.
    // Lift the first bend using the original Blender parting handle.
    const auto& roots = groom.parting();
    for (unsigned i = 0; i < roots.size(); ++i) {
        auto at = [&](int j) -> vec3 { return groom.scalp() * glm::vec4(roots[i][j], 1); };
        const auto p = at(0), q = at(1);
        const auto chord = q - p;
        const auto up = direction(p - scalp, vec3(0, 1, 0));
        const auto across = direction(glm::cross(chord, up), vec3(1, 0, 0));
        const auto change = (at(2) - q - chord) * .5f;
        const auto& lock = locks[i % locks.size()];
        // Short strands use one bundle of the fine layer at the scalp.
        const bool tuft = i >= cfg::guides;
        const float paint = encode(lock, false, light.visibility(p));
        const float lift = tuft ? midSpread : partRise;
        const float radius = (tuft ? midSpread : partWidth) * .5f;
        for (unsigned j = 0; j <= crownSteps; ++j) {
            const float t = float(j) / crownSteps;
            const float arch = t * (1 - t);
            const auto centre = p + t * chord + arch * (4.f * lift * up - t * change);
            const auto slope = chord + ((1 - 2 * t) * (4.f * lift * up - t * change) - arch * change);
            const auto normal = direction(glm::cross(across, slope), up);
            const float r = radius * glm::mix(tipWidth, 1.f, 4 * arch);
            for (unsigned k = 0; k <= 1; ++k) {
                const vec3 pos = centre + across * (k ? r : -r);
                const glm::vec2 uv{float((i % swatches) * pixels + k * (pixels - 1) + .5f) / maskWidth,
                                   (t * (maskRows - 1) / (cfg::points - 1) + .5f) / maskRows};
                auto& v = scene.vertices[next++];
                v = {pos, normal, uv, {across, 1}, {v.position, paint}};
                draw.minimum = glm::min(draw.minimum, pos);
                draw.maximum = glm::max(draw.maximum, pos);
            }
        }
    }
    ++scene.deform.revision;
}
} // namespace hmh::hair
