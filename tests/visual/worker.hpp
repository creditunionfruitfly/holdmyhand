#pragma once
#include "hair/cards.hpp"
#include <algorithm>
#include <filesystem>
#include <optional>
#include <stdexcept>

// Exercise the same deferred completion as the browser, with a worker
// scene and guide storage isolated from the foreground vertex history.
namespace hmh::probe {
inline std::optional<hair::Job> pending;
inline hair::Packet packet;

inline void defer(hair::Job job) {
    if (pending) throw std::logic_error("Overlapping samples");
    packet.capture(job);
    pending.emplace(job);
}

struct Isolated {
    engine::render::Scene scene;
    hair::Guides guides;
    hair::Cards cards;
    explicit Isolated(const std::filesystem::path& folder, unsigned stride = hair::cfg::guideStride)
        : guides(folder / "her.hair.bin", stride), cards(scene, guides, 0) {}

    void deliver() {
        auto job = pending.value();
        pending.reset();
        guides.restore(packet.head, packet.active(guides));
        cards.update(scene, guides, packet.eye, packet.sun);
        const auto shadow = cards.opacity().shadow();
        if (job.vertices.size() != scene.vertices.size() || job.shadow.size() != shadow.size())
            throw std::logic_error("Unexpected buffer size");
        std::ranges::copy(scene.vertices, job.vertices.begin());
        std::ranges::copy(shadow, job.shadow.begin());
        const auto& draw = scene.draws.front();
        job.draw.minimum = draw.minimum;
        job.draw.maximum = draw.maximum;
    }
};
} // namespace hmh::probe
