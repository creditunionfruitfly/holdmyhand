#pragma once
#include "config.hpp"
#include <engine/animation/import.hpp>

namespace hmh::rig {
// Absolute take time in fractional 60 Hz frames. Positive Z is forward in actor space.
struct Course {
    double lane, metres;
};
Course course(double frame);

struct Performer {
    engine::animation::Actor actor;
    engine::animation::Player player;
    int left, right;

    Performer(engine::render::Scene& scene, const std::filesystem::path& file);
    Performer(const Performer&) = delete;
    Performer& operator=(const Performer&) = delete;
    void sample(double seconds, bool rightHand);
    const glm::mat4& joint(std::string_view name) const;
    glm::vec3 eyes() const;
};

struct Performance {
    Performer her, runner;
    bool rightHand{};
    Performance(engine::render::Scene& scene, const std::filesystem::path& folder);
    void sample(double frame, bool right);
    void publish(engine::render::Scene& scene, const glm::mat4& placement, bool motion = false);
    glm::vec3 grip() const;
};
} // namespace hmh::rig
