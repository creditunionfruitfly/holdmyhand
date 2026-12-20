#pragma once
#include "config.hpp"
#include "groom.hpp"
#include "temple-config.hpp"
#include <glm/common.hpp>
#include <cmath>

namespace hmh::hair {
// Local velocity in the figure's axes. Model +X goes to screen left.
// Sample at Her position along the lock, ahead of the trailing camera.
// Mirror the grip independently of the masonry and its alternating falls.
inline glm::vec3 draft(double metres) {
    using namespace temple;
    const auto z = metres + config::link;
    if (z <= start || (z >= galleryBegin && z < galleryEnd)) return {};
    const auto row = (z - (start - config::chunkMetres)) / bay;
    const auto index = unsigned(row);
    const bool right = (index + 1) % banks == 0;
    if (!right && index % banks != 0) return {};
    // A smooth lobe with zero velocity and slope at each jamb. No
    // history resets on crossing the facade or entering the gallery.
    const auto radius = std::abs(2 * (row - index) - 1);
    const auto amount = glm::smoothstep(start, end, z) * (1 - glm::smoothstep(0., 1., radius));
    return glm::vec3(right ? 1.f : -1.f, -cfg::downdraft, 0) * (float(amount) * cfg::crosswind);
}
} // namespace hmh::hair
