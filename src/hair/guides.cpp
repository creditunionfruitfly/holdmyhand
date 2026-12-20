#include "guides.hpp"
#include "record.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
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
        h[7] != strands || h[8] != 3 || h[9] != 32 || std::uint64_t(bytes) != end ||
        stride == 0 || guides % stride)
        throw std::runtime_error("Invalid groom");
    input.seekg(static_cast<std::streamoff>(offset));
    // Retain every root at the part. The first two chords of each
    // authored curve describe the direction as it leaves the scalp.
    roots.resize(guides);
    for (auto& r : roots) {
        input.read(reinterpret_cast<char*>(r.data()), sizeof(r));
        input.seekg(sizeof(Strand) - sizeof(r), std::ios::cur);
    }
    input.seekg(static_cast<std::streamoff>(offset));
    curves.resize(guides / stride);
    for (auto& s : curves) {
        input.read(reinterpret_cast<char*>(s.rest.data()), sizeof(Strand));
        input.seekg((stride - 1) * sizeof(Strand), std::ios::cur);
        for (unsigned k = 1; k < points; ++k) {
            s.length[k] = glm::distance(s.rest[k], s.rest[k - 1]);
            if (!(s.length[k] > 0 && std::isfinite(s.length[k]))) throw std::runtime_error("Invalid guide");
            const float y = s.rest[k].y;
            const float root = glm::smoothstep(pinBase, pinTop, y);
            s.pin[k] = root * root;
            s.pull[k] = dt * stylePull * (styleBase + styleGrowth * glm::smoothstep(styleBottom, styleTop, y));
        }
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

void Guides::load(const std::filesystem::path& path) {
    if (curves.size() != Record::count) throw std::logic_error("Groom density mismatch");
    recording = std::make_shared<Record>(path);
}

void Guides::seek(rig::Performance& take, double frame, bool rightHand) {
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
