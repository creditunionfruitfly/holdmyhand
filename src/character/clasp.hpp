#pragma once
#include <array>
#include <glm/gtc/quaternion.hpp>

namespace hmh::character {
struct Bone {
    const char* name;
    glm::quat rotation; // rest-to-posed in actor space
};
struct Hand {
    glm::vec3 wrist; // relative to common centre in metres
    std::array<Bone, 1 + 5 * 3> bones;
};
float wristSwing(double frame);
struct Clasp {
    Hand her, his;
    float extension;
    // Gap comes from the wrist solver. Swing is the signed stride phase.
    Clasp(bool right, float gap, float swing);
};
} // namespace hmh::character
