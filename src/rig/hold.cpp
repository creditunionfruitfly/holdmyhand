#include "hold.hpp"
#include "character/clasp.hpp"
#include "grasp.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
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
    void orient(quat deformation,float weight=1) const {
        const auto world = glm::quat_cast(who.player.joints()[id]);
        const auto target = deformation * glm::quat_cast(rest);
        check(who.player.rotate(id,glm::normalize(glm::inverse(world) * target),weight));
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

// Absolute targets in the A-pose frame. The three small bends of the
// spine share the arch, leaving the shoulders free to counter the bank.
quat rx(float degrees) { return glm::angleAxis(glm::radians(degrees),vec3(1,0,0)); }
quat ry(float degrees) { return glm::angleAxis(glm::radians(degrees),vec3(0,1,0)); }
quat rz(float degrees) { return glm::angleAxis(glm::radians(degrees),vec3(0,0,1)); }

float pulse(const run::Pose& pose,float beats) {
    return float(std::sin(2*std::numbers::pi*pose.course/(beats*run::rules::beat)));
}

void plant(Performer& her,float sink) {
    using namespace flight::acting;
    for (bool left : {true,false}) {
        Bone thigh(her,left?"thigh_l":"thigh_r"), shin(her,left?"calf_l":"calf_r"), shoe(her,left?"foot_l":"foot_r");
        const auto target=shoe.position()+vec3(0,spring*sink,0);
        const auto fixed=her.player.joints()[shoe.id]*glm::inverse(shoe.rest);
        check(her.player.reach(thigh.id,shin.id,shoe.id,target,shin.position()));
        shoe.orient(glm::quat_cast(fixed));
    }
    const Bone chest(her,"spine_01");
    const auto bend=glm::quat_cast(her.player.joints()[chest.id]*glm::inverse(chest.rest));
    chest.orient(rx(lean*sink)*bend);
}

void fly(Performer& her,const run::Pose& pose,float sign) {
    using namespace flight::acting;
    const auto& f=pose.flight;
    const auto key=[&](float Key::*member) {
        float v=glm::mix(spread.*member,coast.*member,float(f.orbit));
        v=glm::mix(v,cup.*member,float(f.flare));
        v=glm::mix(v,spear.*member,float(f.dive));
        return glm::mix(v,open.*member,float(f.brake));
    };
    const float w=float(f.air);
    const float gusting=pulse(pose,cycle);
    const float rudder=pulse(pose,counter);
    const float steer=float(pose.her/config::dodgeMetres)*(1-float(f.brake));
    const float roll=sign*(key(&Key::roll)+gust*gusting)+bank*steer;
    const float turn=sign*look*float(pose.face.weight);
    const float curve=key(&Key::arch);
    const auto pelvis=ry(sign*key(&Key::yaw))*rz(roll);
    auto set=[&](const char* name,quat q){ Bone(her,name).orient(q,w); };
    set("pelvis",pelvis);
    // Bend the legs out of phase. The feet trail behind the arch in a
    // broad V in free fall, closing as the pressure pod takes the load.
    for (float side : {-1.f,1.f}) {
        const float split=side*sign;
        const auto leg=pelvis*rz(side*key(&Key::spread))*ry(side*cant)*rx(gust*split*gusting-fold);
        const auto lower=leg*rx(key(&Key::shin)+fins*split*rudder);
        set(side>0?"thigh_l":"thigh_r",leg);
        set(side>0?"calf_l":"calf_r",lower);
        set(side>0?"foot_l":"foot_r",lower*rx(key(&Key::toe)));
    }
    const auto spine=[&](float k){return pelvis*rx(k*curve)*ry(-turn*k);};
    set("spine_01",spine(1.f/3));
    set("spine_02",spine(2.f/3));
    const auto chest=spine(1);
    set("spine_03",chest);
    const auto neck=chest*rx(key(&Key::neck)+gust*rudder);
    // The recorded expression is a local neck and face layer. Preserve
    // that aim during the turn and lift the chin on the return.
    if (pose.face.weight<1) Bone(her,"neck_01").orient(neck,w*float(1-pose.face.weight));

    // Aim the free elbow and the palm separately. The linked elbow is
    // solved later against the same contact as the trailing hand.
    const bool left=sign>0;
    const Bone upper(her,left?"upperarm_l":"upperarm_r"), lower(her,left?"lowerarm_l":"lowerarm_r"),
               palm(her,left?"hand_l":"hand_r");
    const auto direction=[&](const Bone& a,const Bone& b,float elevation,float aft) {
        const auto from=glm::normalize(vec3(b.rest[3]-a.rest[3]));
        const auto to=rz(sign*elevation)*ry(sign*aft)*vec3(sign,0,0);
        return chest*quat(from,to);
    };
    const auto arm=direction(upper,lower,key(&Key::elbow)+gust*gusting,key(&Key::sweep));
    const auto wrist=direction(lower,palm,key(&Key::wrist)+fins*rudder,float(f.dive)*sweep);
    upper.orient(arm,w);
    lower.orient(wrist,w);
    // Release the closed stride fist. The arm aims into the relative
    // wind and the palm fans across it. Use the real knuckle plane of
    // the opposite hand, preserving chirality for the mirrored take.
    const auto& rest=character::fit::joints[0][left];
    const auto across=rest[4].rest-rest[13].rest;
    const auto neutral=frame(rest[7].rest-rest[0].rest,across);
    const auto wind=rz(sign*gust*gusting)*glm::normalize(palm.position()-lower.position());
    const auto forward=frame(wind,sign*glm::cross(vec3(0,0,1),wind));
    const auto fan=glm::quat_cast(forward*glm::transpose(neutral));
    palm.orient(fan,w);
    for (unsigned finger=0;finger<5;++finger) {
        const float splay=(2.f-float(finger))*gust*(1-float(f.dive));
        auto digit=rz(sign*splay)*fan;
        for (unsigned joint=0;joint<3;++joint) {
            const auto& bone=rest[1+finger*3+joint];
            const auto axis=glm::normalize(digit*across);
            digit=glm::angleAxis(glm::radians(sign*(gust+fins*float(f.dive))),axis)*digit;
            Bone(her,bone.name).orient(digit,w);
        }
    }
}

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
    const auto& f=pose.flight;
    const bool still=f.still==1;
    take.sample(still?0:pose.gait.frame,right);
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
        if (still) {
            if (f.air>0) layer({pose.face.frame,pose.face.weight*f.air},"neck_01");
            continue;
        }
        layer(pose.wrap);
        layer(pose.face,"spine_01");
        layer(pose.action);
        // A live jump need not follow the scripted fear expression.
        if (pose.move == run::Action::jump && pose.action.frame < run::rules::leap.clear)
            layer({double(run::rules::leap.clear),pose.action.weight},"neck_01");
        if (f.still>0) layer({0,f.still});
    }
    if (f.still>0) swing=glm::mix(swing,flight::acting::trim*float(f.air)*pulse(pose,flight::acting::cycle),float(f.still));
    const character::Clasp grip(right,float(pose.gap),swing);
    const Arm lead(take.her,right,grip.her), his(take.runner,!right,grip.his);
    Hold out;
    out.runner.x = float(pose.her - pose.his);
    out.centre = take.grip() + out.runner * .5f;
    // Lift the live clasp by half a hand breadth. Both shoulders then
    // solve to the same higher contact, independent of the chosen lens.
    out.centre.y += config::handWidth * .5f;
    if (f.air>0 || f.settle>0) {
        using namespace flight::acting;
        const auto pivot=lead.upper.position();
        if (f.air>0) fly(take.her,pose,sign);
        else plant(take.her,float(f.settle));
        const auto displacement=lead.upper.position()-pivot;
        out.pivot=displacement;
        out.runner+=displacement;
        out.centre+=displacement;
        out.root.y=float(f.air*(rise*f.flare-duck*f.dive)-spring*f.settle);
        if (f.air>0) out.root-=displacement;
    }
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
