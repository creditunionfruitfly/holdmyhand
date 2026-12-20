#include "hold.hpp"
#include "character/clasp.hpp"
#include "grasp.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace hmh::rig {
namespace {
using namespace config;
using glm::quat;
using glm::vec3;
using engine::animation::Binding;

void check(bool ok) {
    if (!ok) throw std::runtime_error("Unreachable grip or invalid pose layer");
}

struct Bone {
    Performer& who;
    int id;
    glm::mat4 rest;
    Bone(Performer& p, std::string_view name) : who(p), id(p.actor.rig.bone(name)) {
        const auto& r = who.actor.rig;
        const auto b = std::ranges::find(r.bindings,unsigned(id),&Binding::bone);
        check(b != r.bindings.end());
        rest = glm::inverse(b->inverseBind);
    }
    vec3 position() const { return who.player.joints()[id][3]; }
    void orient(quat deformation) const {
        const auto world = glm::quat_cast(who.player.joints()[id]);
        const auto target = deformation * glm::quat_cast(rest);
        check(who.player.rotate(id,glm::normalize(glm::inverse(world) * target)));
    }
};

glm::mat3 frame(vec3 direction, vec3 offset) {
    const auto x = glm::normalize(direction);
    const auto z = glm::normalize(glm::cross(x,offset));
    return {x,glm::cross(z,x),z};
}

struct Arm {
    Bone upper, lower, hand;
    const character::Hand& target;
    Arm(Performer& p, bool left, const character::Hand& grasp)
        : upper(p,left ? "upperarm_l":"upperarm_r"), lower(p,left ? "lowerarm_l":"lowerarm_r"),
          hand(p,grasp.bones.front().name), target(grasp) {}

    float extension(vec3 wrist, float fraction) const {
        const auto d = upper.position() - wrist;
        const auto length = glm::distance(upper.position(),lower.position()) +
                            glm::distance(lower.position(),hand.position());
        const auto r = length * fraction;
        const auto z2 = r*r - d.x*d.x - d.y*d.y;
        check(z2 > 0);
        return std::sqrt(z2);
    }

    void reach(vec3 wrist, float pole) const {
        auto& who = upper.who;
        const auto a = upper.position();
        check(who.player.reach(upper.id, lower.id, hand.id, wrist, a + vec3(pole,1,0)));
        // Roll the sleeve with the palm while keeping the two solved
        // bone axes fixed. The angle around the forearm is signed.
        const vec3 u = vec3(lower.rest[3] - upper.rest[3]), v = vec3(hand.rest[3] - lower.rest[3]);
        const auto x = lower.position()-a, d = hand.position()-lower.position();
        const auto palm = target.bones.front().rotation;
        const auto best = glm::normalize(quat(glm::normalize(palm*v),glm::normalize(d))*palm);
        const auto forearm = frame(d,-x)*glm::transpose(frame(v,-u));
        const vec3 across = glm::normalize(glm::cross(x,d));
        const vec3 onto = best * (glm::transpose(forearm)*across);
        const auto twist = std::atan2(glm::dot(glm::normalize(d),glm::cross(across,onto)),glm::dot(across,onto));
        const auto base = frame(x,d)*glm::transpose(frame(u,v));
        upper.orient(glm::angleAxis(twist * character::fit::sleeve,glm::normalize(x))*glm::quat_cast(base));
        lower.orient(best);
        for (const auto& joint : target.bones) Bone(who,joint.name).orient(joint.rotation);
    }
};

void glance(Performer& her, vec3 viewer) {
    for (const auto name : {"eye_L","eye_R"}) {
        Bone eye(her,name);
        const auto local = glm::transpose(glm::mat3(eye.rest))[2];
        const vec3 gaze = glm::mat3(her.player.joints()[eye.id])*local;
        const auto facing = glm::dot(gaze,glm::normalize(viewer - eye.position()));
        // Only correct the final fixation. Keep the recorded eye lead.
        const float weight = glm::smoothstep(character::fit::fixation,1.f,facing);
        if (weight > 0) check(her.player.aim(eye.id,local,viewer,character::fit::gaze,weight));
    }
}
}

Hold follow(Performance& take, const run::Pose& pose, bool right) {
    const float sign = right ? -1.f : 1.f;
    take.sample(pose.gait.frame,right);
    float swing = character::wristSwing(pose.gait.frame);
    for (auto l : {pose.wrap,pose.face,pose.action}) {
        if (l.weight > 0)
            swing = glm::mix(swing,character::wristSwing(l.frame),float(l.weight));
    }
    for (auto* actor : {&take.her,&take.runner}) {
        const auto layer = [&](run::Layer source, const char* root = nullptr) {
            if (source.weight > 0)
                check(actor->player.layer(actor->player.clip(),source.frame/hz,float(source.weight),
                      false,root ? actor->actor.rig.bone(root) : -1));
        };
        layer(pose.wrap);
        layer(pose.face,"spine_01");
        layer(pose.action);
        // A live jump need not follow the scripted fear expression.
        if (pose.move == run::Action::jump && pose.action.frame < run::rules::leap.clear)
            layer({double(run::rules::leap.clear),pose.action.weight},"neck_01");
    }
    const character::Clasp grip(right,float(pose.gap),swing);
    const Arm lead(take.her,right,grip.her), his(take.runner,!right,grip.his);
    Hold out;
    out.runner.x = float(pose.her - pose.his);
    out.centre = take.grip() + out.runner * .5f;
    // Lift the live clasp by half a hand breadth. Both shoulders then
    // solve to the same higher contact, independent of the chosen lens.
    out.centre.y += config::handWidth * .5f;
    // Solve the shared depth, then the follower's eye position. No bone
    // scales and no post-skin separation of the two fitted hands.
    out.centre.z = lead.upper.position().z - lead.extension(out.centre + grip.her.wrist,grip.extension)
                   - grip.her.wrist.z;
    const auto target = out.centre + grip.his.wrist;
    out.runner.z = target.z - his.extension(target-out.runner,grip.extension) - his.upper.position().z;
    lead.reach(out.centre + grip.her.wrist, sign*character::fit::poles[0]);
    his.reach(target-out.runner, sign*character::fit::poles[1]);
    if (pose.face.weight > 0) glance(take.her,take.runner.eyes()+out.runner);
    return out;
}
} // namespace hmh::rig
