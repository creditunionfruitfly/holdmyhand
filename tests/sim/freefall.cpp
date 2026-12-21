#include "journey.hpp"
#include "rig/hold.hpp"
#include "core/course.hpp"
#include "grasp.hpp"
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <string>

namespace {
using namespace hmh;
using namespace hmh::run;
using glm::vec3;
void check(bool ok,std::source_location where=std::source_location::current()) {
    if (!ok) throw std::runtime_error("Flight rig at line "+std::to_string(where.line()));
}

void verify(rig::Performance& take,bool right,bool stress) {
    Race race(config::seed,Route::returnDive);
    const auto opening=rig::follow(take,Pose(race,1),right);
    const auto head=take.her.eyes();
    const auto feet=[&](vec3 root){
        std::array<vec3,4> p;
        unsigned j=0;
        for (auto name:{"foot_l","foot_r","ball_l","ball_r"}) p[j++]=vec3(take.her.joint(name)[3])+root;
        return p;
    };
    const auto start=feet(opening.root);
    input::approach(race,Route::sky,false);
    double error{},slip{},reach{},loaded{},fold{},step{},freeStep{};
    vec3 previous{},free{},heel{};
    bool first=true;
    unsigned samples=0;
    while (race.now.finish==Finish::live) {
        auto command=journey::clean(race);
        if (stress && (race.now.next==race.count() ||
            race.eta(race.now.next)>race.warning(race.now.next)+rules::beat)) {
            const auto beat=unsigned(race.now.tick/rules::beat);
            command.steer=beat%2 ? 1. : -1.;
            if (race.now.next==race.count()) command.press=beat%2 ? Action::jump : Action::slide;
        }
        race.step(command);
        for (double alpha : {.5,1.}) {
            const Pose pose(race,alpha);
            const auto h=rig::follow(take,pose,right);
            const auto joint=[&](auto& actor,const char* a,const char* b) {
                return vec3(actor.joint(right?a:b)[3]);
            };
            const auto a=joint(take.her,"hand_l","hand_r");
            const auto b=joint(take.runner,"hand_r","hand_l")+h.runner;
            const auto elbow=joint(take.her,"lowerarm_l","lowerarm_r");
            const auto shoulder=joint(take.her,"upperarm_l","upperarm_r");
            const auto extension=glm::distance(a,shoulder)/(glm::distance(elbow,shoulder)+glm::distance(a,elbow));
            check(extension>0 && extension<1);
            reach=std::max(reach,double(extension));
            error=std::max({error,double(glm::distance((a+b)*.5f,h.centre)),std::abs(glm::distance(a,b)-pose.gap)});
            const auto eye=take.runner.eyes()+h.runner;
            check(eye.z<h.centre.z && h.centre.z<take.her.eyes().z);
            const auto planted=feet(h.root);
            const auto palm=joint(take.her,"hand_r","hand_l")+h.root;
            if (!first && pose.flight.still==1) {
                step=std::max(step,double(glm::distance(previous,h.centre-eye)));
                freeStep=std::max(freeStep,double(glm::distance(free,palm)));
                fold=std::max(fold,double(glm::distance(heel,planted.front())));
            }
            first=false;
            previous=h.centre-eye;
            heel=planted.front();
            free=palm;
            const auto z=distanceAt(pose.course);
            if (z>=flight::end && z<flight::flare) {
                check(pose.flight.air==1 && pose.flight.still==1);
                check(glm::distance(palm,shoulder)>config::rigidGap);
                const auto tip=joint(take.her,"middle_03_r","middle_03_l")+h.root;
                check(glm::distance(tip,palm)>config::handWidth);
            }
            if (z>=flight::acting::plant) {
                for (unsigned i=0;i<start.size();++i)
                    slip=std::max(slip,double(glm::distance(start[i],planted[i])));
                loaded=std::max(loaded,double(-h.root.y));
            }
            ++samples;
        }
    }
    std::cout<<"right="<<right<<" stress="<<stress<<" samples="<<samples<<" error="<<error<<" extension="<<reach
             <<" slip="<<slip<<" loaded="<<loaded<<" palm step="<<step<<" free="<<freeStep<<" heel="<<fold<<std::endl;
    check(step<config::handWidth/2 && freeStep<config::handWidth/2 && fold<config::handWidth/2);
    check(error<character::fit::axisTolerance && slip<config::slipLimit && loaded>config::handWidth);
    check(race.now.finish==Finish::won && glm::distance(take.her.eyes(),head)<config::slipLimit);
    check(std::abs(race.now.tether.her.x)<config::slipLimit && std::abs(race.now.tether.his.x)<config::slipLimit);
}
}
int main(int argc,char** argv) {
    if (argc!=2) return 1;
    engine::render::Scene scene;
    hmh::rig::Performance take(scene,argv[1]);
    for (bool right:{false,true}) for (bool stress:{false,true}) verify(take,right,stress);
}
