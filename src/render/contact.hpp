#pragma once
#include "hair/opacity.hpp"
#include <bit>

namespace hmh {
class ContactLight {
    static constexpr float pitch = studio::span;
    static constexpr int side = int(std::bit_ceil(unsigned(studio::fibreLength / pitch) + 2));
    std::vector<float> density;
    glm::vec3 origin;
    std::vector<unsigned> receivers;
    void deposit(glm::vec3 p, float area);
    float sample(glm::vec3 p) const;

  public:
    ContactLight(const engine::render::Scene&, const rig::Performer&);
    void cover(engine::render::Scene&, const hair::Guides&);
    void beam(engine::render::Scene&, const hair::Opacity&);
};
} // namespace hmh
