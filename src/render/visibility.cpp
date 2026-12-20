#include "visibility.hpp"
#include <algorithm>
#include <fstream>
#include <span>
#include <cmath>
#include <limits>
#include <string>

namespace hmh {
Visibility::Visibility(const std::filesystem::path& file, const rig::Performance& take,
                       const std::filesystem::path& maskFile, const engine::render::Scene& scene)
    : start(take.her.actor.firstVertex),
      count(unsigned(take.her.actor.rig.vertices.size() + take.runner.actor.rig.vertices.size())),
      collar(scene, take) {
    const auto expected = 2 * frames.size() * count;
    std::ifstream input(file, std::ios::binary | std::ios::ate);
    if (!input || std::size_t(input.tellg()) != code.size() + expected + collar.size())
        throw std::runtime_error("Missing or incomplete character visibility");
    input.seekg(0);
    std::array<char, code.size()> header{};
    bytes.resize(expected);
    if (!input.read(header.data(), header.size()) || header != code ||
        !input.read(reinterpret_cast<char*>(bytes.data()), expected) ||
        !input.read(reinterpret_cast<char*>(collar.bytes.data()), collar.size()))
        throw std::runtime_error("Invalid character visibility header");

    // HMHMSK01 stores two UNORM8 values per rig vertex and a SHA-256
    // trailer. character:check validates the digest against both source rigs.
    std::ifstream masks(maskFile, std::ios::binary | std::ios::ate);
    const std::size_t payload = count * sizeof(finish.front());
    if (!masks || std::size_t(masks.tellg()) != header.size() + payload + 32)
        throw std::runtime_error("Missing or incomplete hand masks");
    finish.resize(count);
    masks.seekg(0);
    if (!masks.read(header.data(), header.size()) ||
        std::string_view(header.data(), header.size()) != "HMHMSK01" ||
        !masks.read(reinterpret_cast<char*>(finish.data()), payload))
        throw std::runtime_error("Invalid hand mask header");
    std::vector<float> phase(count, -1.f);
    for (bool her : {true, false}) {
        const auto& who = her ? take.her : take.runner;
        nails(who, her, phase);
        knuckles(scene, who, her, phase);
    }
    for (unsigned i = 0; i < count; ++i)
        if (phase[i] >= 0)
            relief.push_back({i, phase[i]});
}

// Project each nail once in its distal phalanx frame. The authored
// mask locates the dorsal surface and the endpoints, the rounded
// profile supplies a continuous fold even across sparse UV seams.
void Visibility::nails(const rig::Performer& who, bool her, std::vector<float>& field) {
    using namespace studio::plates;
    const auto& actor = who.actor;
    const auto& rig = actor.rig;
    const unsigned offset = actor.firstVertex - start;
    struct Point {
        unsigned id;
        glm::vec3 p, n;
    };
    struct Finger {
        unsigned digit{};
        std::vector<Point> points;
    };
    std::vector<Finger> fingers(rig.bones.size());
    for (auto side : {"_03_l", "_03_r"}) {
        unsigned digit = 0;
        for (auto name : {"thumb", "index", "middle", "ring", "pinky"}) {
            const int i = rig.bone(std::string(name) + side);
            if (i < 0)
                throw std::runtime_error("Missing distal phalanx");
            fingers[i].digit = ++digit;
        }
    }
    for (unsigned i = 0; i < rig.vertices.size(); ++i) {
        const auto& w = rig.influences[i];
        auto best = std::max_element(w.weights.begin(), w.weights.end());
        const auto& bind = rig.bindings[w.bindings[best - w.weights.begin()]];
        auto& finger = fingers[bind.bone];
        if (!finger.digit)
            continue;
        const auto& v = rig.vertices[i];
        const auto p = bind.inverseBind * glm::vec4(v.position, 1);
        finger.points.push_back({offset + i, glm::vec3(p), glm::mat3(bind.inverseBind) * v.normal});
    }
    for (auto& finger : fingers) {
        if (!finger.digit)
            continue;
        const auto k = finger.digit - 1;
        const float aspect = (her ? herAspect : hisAspect)[k];
        const float radius = (her ? herRadius : hisRadius)[k];
        const float depth = her ? herDepth : hisDepth;
        glm::vec3 dorsal(0);
        for (const auto& point : finger.points)
            dorsal += point.n * float(finish[point.id][0]);
        dorsal.y = 0;
        if (!(glm::dot(dorsal, dorsal) > 0))
            throw std::runtime_error("Missing nail mask");
        dorsal = glm::normalize(dorsal);
        const glm::vec3 across(dorsal.z, 0, -dorsal.x);
        glm::vec3 lo(std::numeric_limits<float>::max()), hi(-lo);
        for (auto& point : finger.points) {
            auto& p = point.p;
            p = {glm::dot(p, across), p.y, glm::dot(p, dorsal)};
            if (finish[point.id][0] <= 255 / 2)
                continue;
            lo = glm::min(lo, p);
            hi = glm::max(hi, p);
        }
        if (!(hi.y > lo.y && hi.x > lo.x))
            throw std::runtime_error("Empty nail bed");
        const float half = std::min((hi.y - lo.y) * aspect * .5f, radius);
        for (const auto& point : finger.points) {
            const auto p = point.p;
            const float x = std::abs(p.x - (hi.x + lo.x) * .5f);
            const float u = std::min(x, half);
            const float arc = radius - std::sqrt(radius * radius - u * u);
            const float tip = hi.y - p.y - arc;
            const float fold = p.y - lo.y - arc;
            const float d = std::min({half - x, tip + depth, fold, p.z - lo.z});
            const float coverage = std::clamp(.5f + .5f * d / depth, 0.f, 1.f);
            finish[point.id][0] = static_cast<unsigned char>(std::lround(255 * coverage));
            // Supply the distance outside the plate too. Interpolation
            // against an unmarked point would paint the sidewall ivory.
            field[point.id] = std::clamp(tip / depth, 0.f, 1.f);
        }
    }
}

// Store one transverse crease coordinate in the unused part of the
// hand material. Each support follows the surface across its UV seams.
void Visibility::knuckles(const engine::render::Scene& scene, const rig::Performer& who, bool her,
                          std::vector<float>& field) {
    const auto& actor = who.actor;
    const auto& rig = actor.rig;
    auto joint = [&](const std::string& name) {
        auto it = std::ranges::find(rig.bindings, static_cast<unsigned>(rig.bone(name)),
                                    &engine::animation::Binding::bone);
        if (it == rig.bindings.end())
            throw std::runtime_error("Missing hand joint");
        return glm::inverse(it->inverseBind);
    };
    struct Fold {
        glm::vec3 centre, normal, along, across;
        float radius, strength;
    };
    std::vector<bool> seen(rig.vertices.size());
    for (unsigned d = actor.firstDraw; d < actor.firstDraw + actor.drawCount; ++d) {
        const auto& draw = scene.draws[d];
        const auto& name = scene.materials[draw.material].name;
        if (!name.starts_with(her ? "palm-" : "forearm-"))
            continue;
        const std::string side(1, name.back());
        const auto wrist = joint("hand_" + side);
        const auto first = glm::vec3(joint("index_01_" + side)[3] - wrist[3]);
        const auto last = glm::vec3(joint("pinky_01_" + side)[3] - wrist[3]);
        const auto dorsal = glm::normalize(glm::cross(first, last)) * (side == "l" ? 1.f : -1.f);
        std::vector<Fold> folds;
        unsigned digit = 0;
        for (std::string finger : {"thumb", "index", "middle", "ring", "pinky"}) {
            const float radius = (her ? studio::plates::herRadius : studio::plates::hisRadius)[digit++];
            const auto weights = her ? studio::plates::herFolds : studio::plates::hisFolds;
            int partIndex = 0;
            glm::vec3 previous(0);
            for (auto part : {"_01_", "_02_", "_03_"}) {
                const auto bind = joint(finger + part + side);
                const auto direction = glm::normalize(glm::vec3(bind[1]));
                const auto along = glm::normalize(previous + direction);
                previous = direction;
                const float strength = weights[partIndex++];
                if (finger == "thumb" && partIndex == 1)
                    continue;
                const auto across = glm::normalize(glm::cross(dorsal, along));
                folds.push_back(
                    {glm::vec3(bind[3]), glm::cross(along, across), along, across, radius, strength});
            }
        }
        for (unsigned j = draw.firstIndex; j < draw.firstIndex + draw.indexCount; ++j) {
            const unsigned id = scene.indices[j] - start;
            const unsigned k = scene.indices[j] - actor.firstVertex;
            if (seen[k])
                continue;
            seen[k] = true;
            auto& green = finish[id][0];
            if (green) {
                green = static_cast<unsigned char>(127 + (green + 1) / 2);
                continue;
            }
            const auto& vertex = rig.vertices[k];
            float best = std::numeric_limits<float>::max(), phase = 0, weight = 0;
            for (const auto& f : folds) {
                const auto p = vertex.position - f.centre;
                if (glm::dot(p, p) > 4 * f.radius * f.radius)
                    continue;
                const float x = glm::dot(p, f.across) / f.radius;
                const float y = glm::dot(p, f.along) / f.radius;
                // Bend the line around the joint with the quadratic term
                // of the transverse arc. Extend phase past the fadeout.
                const float t = y - .5f * x * x;
                const float r2 = x * x + t * t;
                if (r2 >= best)
                    continue;
                best = r2;
                phase = std::clamp(.5f + .25f * t, 0.f, 1.f);
                const float facing = std::clamp(glm::dot(f.normal, vertex.normal), 0.f, 1.f);
                weight = f.strength * std::sqrt(facing * (1 - glm::smoothstep(0.f, 1.f, r2)));
            }
            green = static_cast<unsigned char>(std::lround(127 * (1 - weight)));
            if (best < 4 && (weight > 0 || field[id] < 0))
                field[id] = phase;
        }
    }
}

void Visibility::apply(engine::render::Scene& scene, double frame, bool right) const {
    frame = std::clamp(frame, 0., double(frames.back()));
    const auto index = std::lower_bound(frames.begin() + 1, frames.end(), frame) - frames.begin();
    const float t = float((frame - frames[index - 1]) / (frames[index] - frames[index - 1]));
    const auto* a = bytes.data() + count * ((right ? frames.size() : 0) + index - 1);
    const auto* b = a + count;
    auto actors = std::span(scene.vertices).subspan(start, count);
    for (unsigned i = 0; i < count; ++i) {
        auto& v = actors[i];
        // Preserve the iris and sclera colours and the previous XYZ position.
        // R is visibility, B is the palmar surface.
        // G encodes crease depth below 127 and nail coverage above.
        if (v.color.w == 0xffffff) {
            const unsigned occlusion = unsigned(double(a[i] + (b[i] - a[i]) * t) + .5);
            v.color.w = float(occlusion | (finish[i][0] << 8) | (finish[i][1] << 16));
        }
    }
    // Preserve tangent handedness. The fractional distance travels
    // with its original vertex even under a non-rigid grip.
    for (const auto& tip : relief) {
        auto& sign = actors[tip.id].tangent.w;
        sign = std::copysign(1 + tip.distance, sign);
    }
    collar.apply(actors, frame, right);
}
} // namespace hmh
