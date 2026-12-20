#include "performance.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace hmh::rig {
using namespace config;
namespace fs = std::filesystem;
using engine::render::Scene;

Course course(double frame) {
    const double t = std::clamp(frame, 0., double(lastFrame)) / hz;
    const double step = t * cadence;
    const double ramp = rampSteps / cadence;
    const double u = t / ramp;
    // Integral of smoothstep speed, then a constant-speed run.
    const double metres = u < 1 ? takeSpeed * ramp * u * u * u * (1 - u / 2)
                                : takeSpeed * (t - ramp / 2);
    const auto ease = [step](double a, double b) {
        const double x = std::clamp((step - a) / (b - a), 0., 1.);
        return x * x * (3 - 2 * x);
    };
    const double left = ease(dodgeIn, dodgeLeft) * ease(dodgeRight, cross);
    const double right = ease(cross, dodgeRight) * ease(dodgeOut, returnIn);
    return {dodgeMetres * (left - right), metres};
}

Performer::Performer(Scene& scene, const fs::path& file)
    : actor(engine::animation::appendActor(scene, file)),
      left(actor.rig.clip("performance-left")), right(actor.rig.clip("performance-right")) {
    if (left < 0 || right < 0 || !player.bind(actor.rig))
        throw std::runtime_error("Missing character take");
}

void Performer::sample(double seconds, bool rightHand) {
    const int clip = rightHand ? right : left;
    if ((player.clip() != clip && !player.play(clip, false)) || !player.seek(seconds))
        throw std::runtime_error("Cannot sample character take");
}

const glm::mat4& Performer::joint(std::string_view name) const {
    const auto index = actor.rig.bone(name);
    if (index < 0) throw std::runtime_error("Unknown character joint");
    return player.joints()[index];
}

glm::vec3 Performer::eyes() const {
    return glm::vec3(joint("eye_L")[3] + joint("eye_R")[3]) * .5f;
}

Performance::Performance(Scene& scene, const fs::path& folder)
    : her(scene, folder / "her.rig"), runner(scene, folder / "runner.rig") {
    sample(0, false);
}

void Performance::sample(double frame, bool right) {
    if (!std::isfinite(frame)) throw std::invalid_argument("Invalid animation time");
    const double t = std::clamp(frame, 0., double(lastFrame)) / hz;
    her.sample(t, right);
    runner.sample(t, right);
    rightHand = right;
}

void Performance::publish(Scene& scene, const glm::mat4& placement, bool motion) {
    for (auto* person : {&her, &runner}) {
        if (!person->actor.skin(scene, person->player, motion))
            throw std::runtime_error("Cannot deform character");
        scene.nodes[person->actor.node].local = placement;
    }
}

glm::vec3 Performance::grip() const {
    const auto a = her.joint(rightHand ? "hand_l" : "hand_r")[3];
    const auto b = runner.joint(rightHand ? "hand_r" : "hand_l")[3];
    return glm::vec3(a + b) * .5f;
}
} // namespace hmh::rig
