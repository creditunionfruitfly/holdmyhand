#pragma once
#include "guides.hpp"
#include "opacity.hpp"

namespace hmh::hair {
class Cards {
    unsigned vertex, batch;
    struct Lock {
        unsigned pigment;
        glm::vec2 turn;
        std::array<glm::vec3, cfg::points> drift;
    };
    std::vector<Lock> locks;
    Opacity light;

  public:
    const Opacity& opacity() const { return light; }
    Cards(engine::render::Scene& scene, const Guides& groom, unsigned headNode);
    void update(engine::render::Scene& scene, const Guides& groom, glm::vec3 eye, glm::vec3 source);
};
} // namespace hmh::hair
