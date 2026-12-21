#pragma once
#include "performance.hpp"
#include "run/pose.hpp"

namespace hmh::rig {
// Local to the lead actor. Translate the runner node by runner and include
// it in the eye transform. The two palms share centre.
struct Hold {
    glm::vec3 runner{}, centre{};
    // Translate both actors by root. Pivot follows the linked shoulder
    // in model space so even a large roll leaves the clasp in shot.
    glm::vec3 root{}, pivot{};
};
Hold follow(Performance& take, const run::Pose& pose, bool right);
} // namespace hmh::rig
