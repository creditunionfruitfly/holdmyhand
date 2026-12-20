#pragma once
#include "guides.hpp"

namespace hmh::hair {
class Cards {
    unsigned vertex, batch;
    std::vector<float> tints;

public:
    Cards(engine::render::Scene& scene, const Guides& groom, unsigned headNode);
    void update(engine::render::Scene& scene, const Guides& groom, glm::vec3 eye) const;
};
} // namespace hmh::hair
