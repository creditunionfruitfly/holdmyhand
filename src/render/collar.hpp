#pragma once
#include "lookdev.hpp"
#include "rig/performance.hpp"
#include <algorithm>
#include <span>
#include <stdexcept>

namespace hmh {
// A second sampling rate for shadows that move faster than the reaction cues.
// Rebuild the same ordered list from bind positions on the baker and player.
struct Collar {
    static constexpr unsigned stride = studio::collarStride;
    static constexpr unsigned samples = (config::lastFrame + stride - 1) / stride + 1;
    static constexpr unsigned tick(unsigned i) { return std::min(config::lastFrame, i * stride); }
    struct Receiver {
        unsigned id;
        float fraction;
    };
    std::vector<Receiver> points;
    std::vector<unsigned char> bytes;
    Collar(const engine::render::Scene& scene, const rig::Performance& take) {
        const auto& actor = take.her.actor;
        std::vector<bool> found(actor.rig.vertices.size());
        for (unsigned d = actor.firstDraw; d < actor.firstDraw + actor.drawCount; ++d) {
            const auto& draw = scene.draws[d];
            if (scene.materials[draw.material].name != "portrait")
                continue;
            for (unsigned i = draw.firstIndex; i < draw.firstIndex + draw.indexCount; ++i) {
                unsigned j = scene.indices[i] - actor.firstVertex;
                if (j >= found.size() || found[j])
                    continue;
                found[j] = true;
                const auto p = actor.rig.vertices[j].position;
                const auto jaw = studio::jawCentre;
                float low = 1 - glm::smoothstep(jaw.y - studio::jawRadius, jaw.y, p.y);
                float above = glm::smoothstep(studio::collarTop - studio::jawRadius, studio::collarTop, p.y);
                float back = 1 - glm::smoothstep(jaw.z, jaw.z + studio::jawRadius, p.z);
                if (above * low * back > 0)
                    points.push_back({j, above * low * back});
            }
        }
        std::ranges::sort(points, {}, &Receiver::id);
        if (points.empty())
            throw std::runtime_error("Missing collar receivers");
        bytes.resize(size());
    }

    std::size_t size() const { return points.size() * samples * 2; }
    void apply(std::span<engine::render::Vertex> actors, double frame, bool right) const {
        unsigned k = std::min(unsigned(frame) / stride, samples - 2);
        const float t = float((frame - tick(k)) / (tick(k + 1) - tick(k)));
        const auto* a = bytes.data() + (k + (right ? samples : 0)) * points.size();
        const auto* b = a + points.size();
        for (unsigned j = 0; j < points.size(); ++j) {
            const auto [id, weight] = points[j];
            auto& v = actors[id];
            unsigned packed = unsigned(v.color.w);
            float local = float(packed & 255u);
            float broad = a[j] + (b[j] - a[j]) * t;
            float combined = local + std::min(0.f, broad - local) * weight;
            v.color.w = float((packed & ~255u) | unsigned(combined + .5f));
        }
    }
};
} // namespace hmh
