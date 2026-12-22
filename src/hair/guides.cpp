#include "guides.hpp"
#include "record.hpp"
#include "lookdev.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace hmh::hair {
using namespace cfg;
using glm::vec3;
namespace {
constexpr float dt = 1.f / (config::hz * substeps);
vec3 unit(vec3 v, vec3 fallback) {
    const auto n = glm::dot(v, v);
    return n > epsilon * epsilon ? v / std::sqrt(n) : fallback;
}
vec3 cap(vec3 v, float limit) {
    const float d = glm::dot(v, v);
    return d > limit * limit ? v * (limit / std::sqrt(d)) : v;
}
vec3 bend(vec3 v, vec3 axis, float limit) {
    const float cosine = glm::dot(v, axis);
    if (cosine >= limit) return v;
    const auto ortho = v - axis * cosine;
    if (glm::dot(ortho, ortho) <= epsilon * epsilon) return axis;
    return axis * limit + unit(ortho, axis) * std::sqrt(1 - limit * limit);
}
struct Capsule {
    vec3 a, d, low, high;
    float r, inv;
    void init(vec3 from, vec3 to, float radius) {
        a = from;
        d = to - from;
        r = radius;
        inv = 1.f / std::max(glm::dot(d, d), epsilon * epsilon);
        low = glm::min(from, to) - (r + margin * contactBand);
        high = glm::max(from, to) + (r + margin * contactBand);
    }
    // Use the capsule support plane at the parent. The child stays on a
    // sphere about that parent. Deflect before contact, then impose the
    // hard plane on the remaining segment without shortening it.
    void deflect(vec3 root, vec3& u, float length) const {
        const vec3 p = root + u * length;
        if (p.y < low.y || p.y > high.y || p.x < low.x || p.x > high.x ||
            p.z < low.z || p.z > high.z) return;
        const auto offset = root - a;
        const auto delta = offset - d * std::clamp(glm::dot(offset, d) * inv, 0.f, 1.f);
        const float distance = glm::length(delta);
        if (distance <= epsilon) return;
        const auto n = delta / distance;
        const float cosine = glm::dot(n, u);
        const float hard = (r - distance) / length;
        const float lead = hard / leadSegments + margin / length;
        if (cosine < lead)
            u = bend(u, n, std::min(1.f, std::max(hard, glm::mix(cosine, lead, softness))));
    }
};
glm::mat4 deformation(const rig::Performer& her, std::string_view name) {
    const auto& rig = her.actor.rig;
    const auto joint = rig.bone(name);
    for (const auto& binding : rig.bindings)
        if (binding.bone == static_cast<unsigned>(joint))
            return her.player.joints()[joint] * binding.inverseBind;
    throw std::runtime_error("Unbound groom collider");
}

using Root = std::array<vec3, 3>;
struct Binding {
    std::uint32_t triangle;
    float u, v;
    std::uint16_t index[3], region;
    float first, second;
    std::uint32_t seed;
};
static_assert(sizeof(Binding) == 32);
struct Scalp {
    std::vector<vec3> positions;
    std::vector<std::array<std::uint32_t, 3>> faces;

    Scalp(std::ifstream& input, unsigned vertices, unsigned triangles)
        : positions(vertices), faces(triangles) {
        input.read(reinterpret_cast<char*>(positions.data()), sizeof(vec3) * vertices);
        input.read(reinterpret_cast<char*>(faces.data()), sizeof(faces[0]) * triangles);
        for (const auto p : positions)
            if (!std::isfinite(glm::dot(p, p)))
                throw std::runtime_error("Invalid scalp");
        for (const auto& t : faces)
            for (unsigned i : t)
                if (i >= vertices)
                    throw std::runtime_error("Invalid scalp index");
    }

    void append(const Binding& b, std::vector<Root>& roots) const {
        constexpr auto inside = [](float u, float v) {
            return u >= 0 && v >= 0 && u + v <= 1 + epsilon;
        };
        if (b.triangle >= faces.size() || !inside(b.u, b.v) || !inside(b.first, b.second) ||
            b.region >= 4 || b.index[0] >= guides || b.index[1] >= guides || b.index[2] >= guides)
            throw std::runtime_error("Invalid strand binding");
        // Sample all four regions at the rate of the moving locks.
        if (b.seed % guideStride)
            return;
        const auto [i, j, k] = faces[b.triangle];
        const auto a = positions[i];
        const vec3 p = a + b.u * (positions[j] - a) + b.v * (positions[k] - a);
        const auto interpolate = [&](unsigned point) {
            return b.first * roots[b.index[0]][point] + b.second * roots[b.index[1]][point] +
                   std::max(0.f, 1 - b.first - b.second) * roots[b.index[2]][point];
        };
        // Only grow into uncovered skin in front of and below the part.
        // Skip the centre of a clump and stop at the diagonal of its arch.
        const auto gap = p - interpolate(0);
        const float r2 = glm::dot(gap, gap);
        // At the centre part, include roots closer to the seam than the
        // driving guide. Follow only chords crossing the crown laterally.
        // Keep one tuft width clear down the centre of the parting.
        const auto chord = interpolate(1) - interpolate(0);
        const bool part = std::abs(p.x) * 2 < studio::partWidth && std::abs(p.x) * 2 > studio::midSpread &&
                          p.x * chord.x > 0 && gap.x * chord.x < 0 &&
                          chord.x * chord.x > chord.y * chord.y + chord.z * chord.z;
        const bool temple =
            b.region < 2 && gap.z > 0 && gap.y < 0 && r2 >= studio::midSpread * studio::midSpread;
        if ((!part && !temple) ||
            r2 > studio::partRise * studio::partRise + studio::partWidth * studio::partWidth)
            return;
        // Translate the first chord intact so it sweeps along the hairline.
        // The second control brings the tangent back into the parent lock.
        roots.push_back({p, interpolate(1) + gap, interpolate(2)});
    }

    void hairline(std::ifstream& input, std::vector<Root>& roots) const {
        std::vector<Binding> batch(guides);
        for (unsigned remaining = strands; remaining;) {
            const auto count = std::min(remaining, guides);
            input.read(reinterpret_cast<char*>(batch.data()), count * sizeof(Binding));
            for (unsigned i = 0; i < count; ++i)
                append(batch[i], roots);
            remaining -= count;
        }
    }
};
} // namespace

Guides::Guides(const std::filesystem::path& file, unsigned stride) {
    static_assert(std::endian::native == std::endian::little && sizeof(vec3) == 12);
    std::ifstream input(file, std::ios::binary | std::ios::ate);
    input.exceptions(std::ios::badbit | std::ios::failbit);
    const auto bytes = input.tellg();
    input.seekg(0);
    std::array<std::uint32_t, 10> h;
    input.read(reinterpret_cast<char*>(h.data()), sizeof(h));
    const auto offset = sizeof(h) + (std::uint64_t(h[3]) + h[4]) * sizeof(vec3);
    const auto end = offset + std::uint64_t(guides) * sizeof(Strand) + std::uint64_t(strands) * h[9];
    if (std::memcmp(h.data(), "HMHHAIR", 8) || h[2] != 1 || h[5] != guides || h[6] != points ||
        h[7] != strands || h[8] != 3 || h[9] != sizeof(Binding) || std::uint64_t(bytes) != end ||
        stride == 0 || guides % stride)
        throw std::runtime_error("Invalid groom");
    const Scalp scalp(input, h[3], h[4]);
    // Retain the first two chords of every curve, even when not simulated.
    roots.resize(guides);
    // For lighter passes choose from the exact set exercised by the full
    // collision sweep. Uniformly skipping entries in authoring order can
    // accidentally remove a whole sweep of hair above one shoulder.
    const unsigned base = std::min(stride,guideStride);
    curves.resize(guides / base);
    for (unsigned i = 0; i < guides; ++i) {
        Strand section;
        input.read(reinterpret_cast<char*>(section.data()), sizeof(section));
        std::copy_n(section.begin(), roots[i].size(), roots[i].begin());
        for (const auto p : roots[i])
            if (!std::isfinite(glm::dot(p, p)))
                throw std::runtime_error("Invalid guide root");
        if (i % base)
            continue;
        auto& s = curves[i / base];
        s.rest = section;
        for (unsigned k = 1; k < points; ++k) {
            s.length[k] = glm::distance(s.rest[k], s.rest[k - 1]);
            if (!(s.length[k] > 0 && std::isfinite(s.length[k]))) throw std::runtime_error("Invalid guide");
            const float y = s.rest[k].y;
            const float root = glm::smoothstep(pinBase, pinTop, y);
            s.pin[k] = root * root;
            s.pull[k] = dt * stylePull * (styleBase + styleGrowth * glm::smoothstep(styleBottom, styleTop, y));
        }
    }
    scalp.hairline(input, roots);
    if (stride > base) {
        // Greedy farthest-point sampling in curve space, over the part,
        // crown and collar. Free-moving tips shouldn't decide scalp cover.
        std::vector<float> nearest(curves.size(),std::numeric_limits<float>::max());
        std::vector<State> keep;
        keep.reserve(guides / stride);
        unsigned chosen = 0;
        for (unsigned n = 0; n < guides / stride; ++n) {
            keep.push_back(curves[chosen]);
            const auto& picked = keep.back().rest;
            for (unsigned i = 0; i < curves.size(); ++i) {
                float d = 0;
                for (unsigned k = 0; k < studio::collarPoints; ++k) {
                    const auto v = curves[i].rest[k] - picked[k];
                    d += glm::dot(v,v);
                }
                nearest[i] = std::min(nearest[i],d);
            }
            chosen = unsigned(std::ranges::max_element(nearest) - nearest.begin());
        }
        curves = std::move(keep);
    }
}

Guides::Pose Guides::pose(const rig::Performer& her, unsigned frame) const {
    Pose p;
    p.head = deformation(her, "head");
    unsigned index = 0;
    for (const auto& proxy : colliders) {
        auto m = deformation(her, proxy.joint);
        p.body[index++] = {m * glm::vec4(proxy.a, 1), m * glm::vec4(proxy.b, 1), proxy.radius};
    }
    for (std::string side : {"_l", "_r"}) {
        const vec3 shoulder = her.joint("upperarm" + side)[3], elbow = her.joint("lowerarm" + side)[3];
        const vec3 wrist = her.joint("hand" + side)[3], fingers = her.joint("middle_02" + side)[3];
        p.body[index++] = {shoulder, elbow, upperArm};
        p.body[index++] = {elbow, wrist, lowerArm};
        p.body[index++] = {wrist, fingers, palm};
    }
    auto velocity = [](double t) {
        const auto a = rig::course(t), b = rig::course(t - 1);
        return glm::dvec3(a.lane - b.lane, 0, a.metres - b.metres) * double(config::hz);
    };
    const vec3 speed = velocity(frame);
    const vec3 accel = (velocity(frame) - velocity(double(frame) - 1)) * double(config::hz);
    p.force = vec3(-speed.x, 0, -speed.z * flow) * airDrag - accel * accelerationWeight;
    p.force.y -= gravity;
    return p;
}

void Guides::solve(const Pose& to) {
    for (auto& s : curves) s.previous = s.current;
    for (unsigned sub = 1; sub <= substeps; ++sub) {
        const float t = float(sub) / substeps;
        const auto head = last.head * (1 - t) + to.head * t;
        const vec3 force = glm::mix(last.force, to.force, t) * (dt * dt);
        std::array<Capsule, std::tuple_size_v<decltype(to.body)>> body;
        for (unsigned j = 0; j < body.size(); ++j) {
            const auto& a = last.body[j];
            const auto& b = to.body[j];
            body[j].init(glm::mix(a.a, b.a, t), glm::mix(a.b, b.b, t), b.radius);
        }
        for (auto& s : curves) {
            Strand predicted, next;
            next[0] = head * glm::vec4(s.rest[0], 1);
            vec3 previous{};
            for (unsigned i = 1; i < points; ++i) {
                const vec3 root = next[i - 1];
                const vec3 dir = glm::mat3(head) * (s.rest[i] - s.rest[i - 1]);
                const vec3 tangent = unit(dir, vec3(0, -1, 0));
                if (i == 1) previous = tangent;
                if (s.pin[i] == 1) {
                    predicted[i] = next[i] = root + tangent * s.length[i];
                    previous = tangent;
                    continue;
                }
                const vec3 base = s.current[i] + s.velocity[i] * (dt * retention) + force;
                predicted[i] = glm::mix(glm::mix(base, root + dir, s.pin[i]), root + dir, s.pull[i]);
                auto u = bend(unit(predicted[i] - root, tangent), tangent, restCos);
                u = bend(u, unit(glm::mix(previous, tangent, blendBend), tangent), bendCos);
                // A tip may be many links from the contact. Limit changes in
                // direction before they propagate down the whole chain.
                const auto before = (s.current[i] - s.current[i - 1]) / s.length[i];
                u = unit(before + cap(u - before, turnLimit), tangent);
                if (s.rest[i].y < collisionBelow) {
                    const auto adjacent = bend(u, previous, contactBendCos);
                    u = unit(u + cap(adjacent - u, neighbourLimit), u);
                    for (const auto& c : body) c.deflect(root, u, s.length[i]);
                    u = bend(u, vec3(0, 1, 0), std::min(1.f, (cfg::floor - root.y) / s.length[i]));
                }
                // The contact cone can be narrow at a grazing shoulder.
                // Renormalize after projection to keep the arc length exact.
                previous = unit(u, tangent);
                next[i] = root + previous * s.length[i];
            }
            for (unsigned i = 1; i < points; ++i) {
                const vec3 delta = i + 1 == points ? vec3(0) : (predicted[i + 1] - next[i + 1]) * damping;
                s.velocity[i] = cap((next[i] - s.current[i] + cap(delta, correctionCap)) / dt, speedCap);
            }
            s.current = next;
        }
    }
    last = to;
}

void Guides::begin(const rig::Performer& her, bool separate) {
    // Live motion owns the solver. Keep no recording cache for this run.
    recording.reset();
    tick = 0;
    wind = vec3(0);
    const auto start = pose(her,0);
    output.resize(curves.size());
    batch.reset();
    if (separate) {
        auto& plan = batch.emplace();
        plan.reset = 1;
        plan.append(start);
    } else settleAt(start);
    sample(her,1);
}

void Guides::settleAt(const Pose& start) {
    last = start;
    for (auto& s : curves) {
        // At the ear a fast turn can sweep the first free chord through
        // the helix. Pin up to the start of collision coverage.
        for (unsigned k = 1; k < points; ++k)
            if (s.rest[k].y >= collisionBelow) s.pin[k] = 1;
        s.velocity.fill(vec3(0));
        for (unsigned k = 0; k < points; ++k)
            s.current[k] = last.head * glm::vec4(s.rest[k],1);
    }
    for (unsigned i = 0; i <= settle; ++i) solve(last);
    for (auto& s : curves) s.previous = s.current;
}

void Guides::partition(unsigned id, unsigned count) {
    if (!count || id >= count || size() % count || tick >= 0 || recording || batch || !output.empty())
        throw std::logic_error("Invalid groom partition");
    const auto width = size() / count;
    const auto first = curves.begin() + id*width;
    curves = std::vector<State>(first, first + width);
    roots.clear();
    output.resize(width);
}

std::span<const Strand> Guides::apply(const Motion& plan) {
    if (output.empty() || batch || plan.reset > 1 || plan.count > plan.ticks.size() ||
        (plan.reset ? !plan.count : tick < 0) || !(plan.blend >= 0 && plan.blend <= 1))
        throw std::logic_error("Invalid guide stream");
    if (plan.reset) {
        tick = 0;
        settleAt(plan.ticks[0]);
    }
    for (unsigned i = plan.reset; i < plan.count; ++i) {
        solve(plan.ticks[i]);
        ++tick;
    }
    currentHead = plan.head;
    blend = plan.blend;
    interpolate();
    return output;
}

void Guides::step(const rig::Performer& her, double rightMetres, double forwardMetres, vec3 air) {
    if (output.empty()) throw std::logic_error("No live groom");
    auto target = pose(her,0);
    const vec3 speed = glm::dvec3(-rightMetres,0,forwardMetres) * double(config::hz);
    const vec3 accel = (speed-wind)*float(config::hz);
    wind = speed;
    target.force = (vec3(-speed.x,0,-speed.z*flow) + air)*airDrag - accel*accelerationWeight;
    target.force.y -= gravity;
    if (batch) batch->append(target);
    else solve(target);
    ++tick;
}

void Guides::sample(const rig::Performer& her, float alpha) {
    if (output.empty() || !(alpha >= 0 && alpha <= 1)) throw std::logic_error("Invalid live groom time");
    currentHead = deformation(her,"head");
    blend = alpha;
    if (batch) {
        batch->head = currentHead;
        batch->blend = alpha;
    } else interpolate();
}

void Guides::interpolate() {
    const float alpha = blend;
    const auto rotation = glm::mat3(currentHead);
    for (unsigned i = 0; i < size(); ++i) {
        const auto& s = curves[i];
        auto& o = output[i];
        o[0] = currentHead * glm::vec4(s.rest[0],1);
        auto lastPoint = glm::mix(s.previous[0],s.current[0],alpha);
        for (unsigned k = 1; k < points; ++k) {
            const auto p = glm::mix(s.previous[k],s.current[k],alpha);
            const auto axis = s.pin[k] == 1 ? rotation*(s.rest[k]-s.rest[k-1]) : p-lastPoint;
            o[k] = o[k-1] + s.length[k]*unit(axis,vec3(0,-1,0));
            lastPoint = p;
        }
    }
}

void Guides::load(const std::filesystem::path& path) {
    if (curves.size() != Record::count) throw std::logic_error("Groom density mismatch");
    recording = std::make_shared<Record>(path);
}

void Guides::seek(rig::Performance& take, double frame, bool rightHand) {
    if (!output.empty()) throw std::logic_error("Cannot seek a live groom");
    if (!std::isfinite(frame)) throw std::invalid_argument("Invalid groom time");
    frame = std::clamp(frame, 0., double(config::lastFrame));
    const int stop = int(std::ceil(frame));
    if (recording) {
        take.sample(frame, rightHand);
        last.head = deformation(take.her, "head");
        const auto a = recording->read(unsigned(frame), rightHand);
        const auto b = recording->read(unsigned(stop), rightHand);
        const float t = float(frame - std::floor(frame));
        for (unsigned i = 0; i < curves.size(); ++i) {
            auto& s = curves[i];
            s.current[0] = last.head * glm::vec4(s.rest[0], 1);
            for (unsigned j = 1; j < points; ++j) {
                const vec3 rest = last.head * glm::vec4(s.rest[j], 1);
                const auto target = s.pin[j] == 1 ? rest : rest + glm::mix((*a)[i][j], (*b)[i][j], t);
                const auto parent = s.current[j-1];
                // Restore exact segment length after quantization and interpolation.
                s.current[j] = parent + unit(target - parent, vec3(0, -1, 0)) * s.length[j];
            }
        }
        blend = 1;
        return;
    }
    if (tick < 0 || tick > stop || right != rightHand) {
        tick = 0;
        right = rightHand;
        take.sample(0, right);
        last = pose(take.her, 0);
        for (auto& s : curves) {
            s.velocity.fill(vec3(0));
            for (unsigned i = 0; i < points; ++i) s.current[i] = last.head * glm::vec4(s.rest[i], 1);
        }
        for (unsigned i = 0; i <= settle; ++i) solve(last);
    }
    while (tick < stop) {
        take.sample(++tick, right);
        solve(pose(take.her, tick));
    }
    blend = float(1 - (stop - frame));
    take.sample(frame, right);
}
} // namespace hmh::hair
