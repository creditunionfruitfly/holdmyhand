#include "journey.hpp"
#include "rig/hold.hpp"
#include "character/clasp.hpp"
#include "grasp.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

using namespace hmh;
using glm::vec3;
namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
using rig::Performer;
vec3 position(const Performer& actor, const char* name) {
    return vec3(actor.joint(name)[3]);
}

void trace(rig::Performance& pair, bool right, bool stress, std::ofstream& file) {
    run::Race race;
    Sfc32 stream(config::seed);
    const auto& s = race.now;
    double worst{}, reach{}, gap{}, pull{};
    const auto& her = pair.her;
    const auto& him = pair.runner;
    const auto radius = [](const Performer& who, bool left) {
        const auto shoulder = position(who,left?"upperarm_l":"upperarm_r");
        const auto elbow = position(who,left?"lowerarm_l":"lowerarm_r");
        const auto wrist = position(who,left?"hand_l":"hand_r");
        return glm::distance(wrist,shoulder) / (glm::distance(wrist,elbow)+glm::distance(elbow,shoulder));
    };
    while (s.finish == run::Finish::live) {
        auto input = journey::precision(race);
        if (stress && s.tick % run::rules::blend == 0) input.press =
            stream.next() & 1 ? run::Action::jump : run::Action::slide;
        race.step(input);
        for (double alpha : {.5,1.}) {
            const run::Pose pose(race,alpha);
            const auto hold = rig::follow(pair,pose,right);
            const auto a = position(her,right?"hand_l":"hand_r");
            const auto b = position(him,right?"hand_r":"hand_l")+hold.runner;
            const auto u = radius(her,right), v = radius(him,!right);
            check(u > 0 && v > 0 && u < 1 && v < 1, "arm overextension");
            check(std::abs(u-v) < character::fit::axisTolerance, "asymmetric load");
            const auto distance = glm::distance(a,b);
            check(std::isfinite(distance), "invalid hand");
            gap = std::max(gap,std::abs(distance-pose.gap));
            reach = std::max({reach,double(u),double(v)});
            pull = std::max(pull,pose.tension);
            worst = std::max(worst,double(glm::distance((a+b)*.5f,hold.centre)));
            if (!stress && file.is_open()) {
                const auto eye = him.eyes() + hold.runner;
                file << right << ',' << pose.course << ',' << pose.her << ',' << pose.his << ','
                     << pose.tension << ',' << distance << ',' << u << ',' << v << ','
                     << unsigned(pose.reaction) << ',' << pose.face.frame;
                for (auto point : {a,b,hold.centre,eye})
                    file << ',' << point.x << ',' << point.y << ',' << point.z;
                file << '\n';
            }
        }
    }
    std::cout << "right=" << right << " stress=" << stress << " peak=" << pull
              << " wrist error=" << gap << " midpoint=" << worst << " reach=" << reach << '\n';
    check(worst < config::floorLimit && gap < config::floorLimit, "grip separated");
    check(pull > config::lookPull, "no live tension");
}
}

int main(int argc, char** argv) {
    if (argc < 2) return 1;
    std::ofstream file;
    if (argc == 3) {
        file.exceptions(std::ios::failbit | std::ios::badbit);
        file.open(argv[2]);
        file << std::setprecision(9) << "right,course,lead,runner,tension,gap_m,reach_her,reach_him,reaction,face"
                ",her_x,her_y,her_z,his_x,his_y,his_z,palm_x,palm_y,palm_z,eye_x,eye_y,eye_z\n";
    }
    engine::render::Scene scene;
    rig::Performance pair(scene,argv[1]);
    for (bool right : {false,true})
        for (bool stress : {false,true}) trace(pair,right,stress,file);
}
