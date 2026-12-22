#include "follower.hpp"
#include "lookdev.hpp"
#include "paris-config.hpp"
#include "core/course.hpp"
#include <numbers>

namespace hmh {
using glm::vec3;

bool Comfort::valid() const {
    const auto unit = [](float x){ return x >= 0 && x <= 1; };
    return fov >= lens::minimum && fov <= lens::maximum &&
           unit(pull) && unit(bob) && unit(shake) && unit(kick);
}

void Follower::calibrate(rig::Performance& take, bool right) {
    // Estimate the DC component of the actual eye-bone trajectory over a
    // complete neutral stride. Sample evenly, including the fractional wrap.
    constexpr double span = 2 * run::rules::beat;
    constexpr auto count = unsigned(span)+1;
    run::Race reference;
    glm::dvec3 mean{};
    for (unsigned i=0; i<count; ++i) {
        reference.now.course = config::rampSteps * run::rules::beat + run::rules::blend + span*i/count;
        const auto pair = rig::follow(take,run::Pose(reference,1),right);
        mean += glm::dvec3(take.runner.eyes()+pair.runner);
    }
    steady = mean / double(count);
    // Keep a full wrist excursion ahead of the stabilized viewpoint. The
    // hand can come this far back while a cross-body turn reverses a pull.
    steady.z -= float(config::rigidGap-config::neutralGap);
}

engine::render::Perspective Follower::view(vec3 eyes, const rig::Hold& hold, const run::Pose& pose,
                                           bool right, float aspect, const Comfort& c) const {
    if (!c.valid()) throw std::logic_error("Invalid comfort setting");
    const float sign = right ? -1.f : 1.f;
    const vec3 tracking = eyes + hold.runner;
    // Keep the jump and slide at their actual height. Removing cadence
    // must not lift the camera through the girder or leave it on the ground.
    const float weight = glm::mix(c.bob,1.f,float(pose.action.weight));
    const auto eye = glm::mix(steady+vec3(hold.runner.x,hold.pivot.y,hold.pivot.z),tracking,weight);
    const auto change = float(pose.chaos * run::rules::speedup);
    const auto tangent = std::tan(glm::radians(c.fov)*.5f) * (1 + c.kick*change);
    const auto limit = glm::radians(lens::maximum);
    // The only new camera movement outside a fall follows the foot
    // plant. Track Her approach from behind and recover at eye level.
    const auto z = float(distanceAt(pose.course));
    const float landing = float(pose.flight.brake) *
        (glm::smoothstep(flight::acting::brake,flight::acting::upright,z) -
         glm::smoothstep(flight::acting::compression,flight::acting::settle,z));
    const auto fov = glm::mix(std::min(limit,2*std::atan(tangent)),limit,
                              c.kick*(flight::acting::wide*float(pose.flight.air)+landing));
    // The rigid stop supplies a physical bound on angular deflection.
    // Pull toward Her in the local frame. The bank follows the lateral
    // component only, so a straight jump never tilts the horizon.
    const float arc = float(config::rigidGap-config::neutralGap) / config::link;
    const float lean = -std::clamp((hold.runner.x-hold.pivot.x)/float(config::rigidGap),-1.f,1.f) *
                       c.pull * float(pose.tension) * arc;
    // One decaying recoil over the measured impact envelope, zero at both
    // ends. No wall-clock motion while paused.
    const auto kick = float(pose.impact);
    const float shake = c.shake * float(config::restGap-config::neutralGap) / config::link *
                        kick * std::sin((1-kick)*2*std::numbers::pi_v<float>);
    const float flightSlope = glm::mix(studio::quaySlope,flight::acting::pitch,float(pose.flight.air)*c.pull);
    const float slope = glm::mix(flightSlope,flight::acting::touch,landing*c.pull) + lens::crop * std::max(
        0.f,std::tan(glm::radians(lens::base)*.5f)-tangent);
    const auto aim = glm::normalize(vec3(sign*studio::yawOffset+lean,-slope+shake,1));
    return {eye,aim,fov,aspect,studio::nearPlane,quay::farPlane,glm::normalize(vec3(lean,1,0))};
}
} // namespace hmh
