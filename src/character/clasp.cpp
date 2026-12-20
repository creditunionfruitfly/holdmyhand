#include "clasp.hpp"
#include "grasp.hpp"
#include "config.hpp"
#include <numbers>
#include <algorithm>
#include <cmath>

namespace hmh::character {
namespace {
using glm::mat3;
using glm::vec3;
mat3 frame(vec3 forward, vec3 lateral) {
    const auto x = glm::normalize(forward);
    const auto z = glm::normalize(glm::cross(x, lateral));
    return {x, glm::cross(z,x), z};
}
mat3 rx(float a) { return glm::mat3_cast(glm::angleAxis(a,vec3(1,0,0))); }
mat3 ry(float a) { return glm::mat3_cast(glm::angleAxis(a,vec3(0,1,0))); }
mat3 rz(float a) { return glm::mat3_cast(glm::angleAxis(a,vec3(0,0,1))); }

Hand pose(unsigned k, bool right, unsigned index, float t, mat3 world) {
    const auto& rest = fit::joints[k][right != bool(k)];
    const auto at = [&](unsigned j) {
        return std::lerp(fit::values[index][k][j],fit::values[index+1][k][j],t);
    };
    Hand result;
    result.wrist = world * vec3(at(0),at(1),at(2));
    // The two palms face one another. The finger frame below is always
    // right-handed, even when the authored clasp has been reflected.
    if (k) world[2] *= -1;
    const auto axis = world * rz(at(5)) * ry(at(4)) * rx(at(3));
    const auto basis = frame(rest[7].rest-rest[0].rest, rest[4].rest-rest[13].rest);
    const auto hand = frame(axis[1], -axis[0]) * glm::transpose(basis);
    auto& bones = result.bones;
    bones[0] = {rest[0].name, glm::normalize(glm::quat_cast(hand))};
    for (unsigned j = 0; j < 5; ++j) {
        for (unsigned i = 0; i < 3; ++i) {
            const unsigned n = 1 + 3*j + i;
            mat3 target;
            if (j == 0) {
                target = axis * rz(at(9+i)) * rx(-at(6+i));
            } else {
                const unsigned first = 12 + 3*(j-1);
                const auto angle = at(first) + (i ? at(first+1) : 0.f) + (i == 2 ? at(23+j) : 0.f);
                target = axis * rx(-angle) * rz(at(first+2) * fit::spread[i]);
            }
            // Absolute phalanx directions avoid accumulating spread down
            // the chain. Shortest swing retains the rest nail orientation.
            const auto from = glm::normalize(hand * rest[n].axis);
            const auto to = glm::normalize(target[1]);
            const glm::quat swing(1.f + glm::dot(from,to), glm::cross(from,to));
            bones[n] = {rest[n].name, glm::normalize(swing * bones[0].rotation)};
        }
    }
    return result;
}
}

float wristSwing(double frame) {
    constexpr auto step = 1 / config::cadence;
    constexpr auto off = fit::takeoff * step + fit::stance;
    constexpr auto skip = fit::flight - (step - fit::stance);
    const auto t = frame / config::hz;
    const auto phase = t < off ? t / step : t >= off + fit::flight ? (t - skip) / step :
        off / step + (t - off) / fit::flight * (1 - fit::stance / step);
    return float(std::sin(std::numbers::pi * phase));
}

Clasp::Clasp(bool right, float gap, float swing) {
    unsigned i = 0;
    while (i + 2 < std::size(fit::width) && fit::width[i+1] < gap) ++i;
    // Wrist positions are linear between stations. Their separation is
    // the length of that interpolated vector, so solve its quadratic.
    auto difference = [](unsigned j) {
        const auto& a = fit::values[j][0];
        const auto& b = fit::values[j][1];
        return vec3(b[0]-a[0], b[1]-a[1], b[2]-a[2]);
    };
    const auto d = difference(i), delta = difference(i+1) - d;
    gap = std::clamp(gap,fit::width[0],fit::width[std::size(fit::width)-1]);
    const auto a = glm::dot(delta,delta), b = glm::dot(d,delta);
    const auto c = glm::dot(d,d) - gap*gap;
    const auto t = std::clamp(-c / (b+std::sqrt(b*b-a*c)),0.f,1.f);
    const auto weight = (i+t) / (std::size(fit::width)-1);
    extension = std::lerp(fit::fraction[0],fit::fraction[1],weight);
    const float sign = right ? -1.f : 1.f;
    auto world = ry(sign*(fit::yaw[0] + fit::yaw[1]*swing)) * rx(fit::pitch) * rz(sign*fit::handle);
    world[0] *= sign;
    her = pose(0,right,i,t,world);
    his = pose(1,right,i,t,world);
    const auto centre = (her.wrist + his.wrist) * .5f;
    her.wrist -= centre;
    his.wrist -= centre;
}
} // namespace hmh::character
