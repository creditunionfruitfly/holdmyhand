#pragma once
#include "rig/hold.hpp"
#include "comfort.hpp"
#include <engine/render/camera.hpp>

namespace hmh {
struct Comfort {
    float fov = lens::base, pull = lens::pull, bob = lens::bob;
    float shake = lens::shake, kick = lens::kick;
    bool fringe = lens::fringe, shutter = lens::shutter;

    void reduce() {
        pull = bob = shake = kick = 0;
        fringe = shutter = false;
    }
    bool valid() const;
};

struct Follower {
    glm::vec3 steady{};
    void calibrate(rig::Performance&,bool right);
    // Everything here is local to the lead actor. The renderer transforms
    // the stabilized mid-eye position, viewing direction and horizon once.
    engine::render::Perspective view(glm::vec3 eyes, const rig::Hold&, const run::Pose&,
                                     bool right, float aspect, const Comfort&) const;
};
} // namespace hmh
