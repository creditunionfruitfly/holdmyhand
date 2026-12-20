#pragma once
#include "performance.hpp"
#include "run/pose.hpp"

namespace hmh::rig {
// Local to the lead actor. Translate the runner node by runner and include
// it in the eye transform. The two palms share centre.
struct Hold {
    glm::vec3 runner{}, centre{};
};
Hold follow(Performance& take, const run::Pose& pose, bool right);
} // namespace hmh::rig
