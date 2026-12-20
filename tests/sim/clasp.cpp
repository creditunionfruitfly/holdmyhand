#include "character/clasp.hpp"
#include "grasp.hpp"
#include "rig/performance.hpp"
#include <iostream>
#include <algorithm>
using namespace hmh;
using glm::vec3;
namespace {
float error(const rig::Performer& who, const character::Hand& hand, vec3 middle) {
    float worst = glm::distance(vec3(who.joint(hand.bones[0].name)[3]),middle+hand.wrist);
    for (const auto& bone : hand.bones) {
        const auto& r = who.actor.rig;
        const auto joint = r.bone(bone.name);
        const auto it = std::ranges::find(r.bindings, unsigned(joint), &engine::animation::Binding::bone);
        if (it == r.bindings.end()) throw std::runtime_error("Missing grasp joint");
        const auto deformed = glm::mat3(who.joint(bone.name) * it->inverseBind);
        const auto expected = glm::mat3_cast(bone.rotation);
        for (unsigned k = 0; k < 3; ++k)
            worst = std::max(worst,glm::distance(expected[k],deformed[k]));
    }
    return worst;
}
}

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    engine::render::Scene scene;
    rig::Performance take(scene, argv[1]);
    for (bool right : {false,true}) {
        double worst{}, drift{};
        for (unsigned i = 0; i <= config::lastFrame; ++i) {
            take.sample(i,right);
            const vec3 a = take.her.joint(right?"hand_l":"hand_r")[3];
            const vec3 b = take.runner.joint(right?"hand_r":"hand_l")[3];
            const auto gap = glm::distance(a,b);
            const float swing = character::wristSwing(i);
            const character::Clasp clasp(right,gap,swing);
            const auto width = glm::distance(clasp.her.wrist,clasp.his.wrist);
            drift = std::max(drift,double(std::abs(width-gap)));
            const auto h = error(take.her,clasp.her,take.grip()), m = error(take.runner,clasp.his,take.grip());
            worst = std::max({worst,double(h),double(m)});
        }
        std::cout << "right=" << right << " basis=" << worst << " drift=" << drift << '\n';
        if (!(worst < character::fit::axisTolerance && drift < config::floorLimit)) return 2;
    }
}
