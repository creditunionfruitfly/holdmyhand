#include "render/walkers.hpp"
#include <iostream>

using namespace hmh;
namespace {
void check(bool ok,const char* detail) {
    if(!ok) throw std::runtime_error(detail);
}
}
int main(int argc,char** argv) {
    if(argc!=2) return 1;
    engine::render::Scene scene;
    Walkers walkers;
    walkers.load(scene,argv[1]);
    check(scene.deform.firstVertex==0 && scene.nodes.size()==2,"expected two lines");
    const auto* vertices=scene.vertices.data();
    for(const auto seed:{config::seed,config::seed+1}) {
        run::Race race(seed,run::Route::miami);
        unsigned index=0;
        for(unsigned i=0;i<tokyo::gates.size();++i) {
            const auto& gate=tokyo::gates[i];
            if(gate.hazard!=tokyo::Hazard::crowd) continue;
            const auto lane=race.lateral(run::Race::streets+i);
            auto& body=scene.nodes.at(index);
            const auto draw=std::ranges::find(scene.draws,index,&engine::render::Draw::node);
            check(draw!=scene.draws.end(),"missing draw");
            auto reach=[&](double frame) {
                walkers.place(scene,race,frame);
                check(body.visible && vertices==scene.vertices.data(),"lost actor");
                const auto local=glm::vec3(body.local[3]);
                check(std::abs(local.z-distanceAt(frame)+gate.metres)<tokyo::joint,"origin drift");
                check(lane*body.local[2].x<0,"moving away from street");
                check(std::abs(draw->minimum.y)<tokyo::joint,"floating shoes");
                return draw->maximum.z;
            };
            const auto plant=gate.frame-gate.signal.frames*(1-tokyo::brace);
            const auto waiting=reach(gate.frame-(gate.metres-tokyo::end)*config::hz/config::takeSpeed);
            const auto walking=reach(plant-config::hz);
            const auto standing=reach(plant);
            check(standing>walking && walking>waiting,"missing foot transfer");
            for(double offset:{-run::rules::front-gate.halfDepth,0.,config::link+gate.halfDepth-tokyo::joint}) {
                const auto edge=reach(gate.frame+offset*config::hz/config::takeSpeed);
                check(std::abs(body.local[3].x-lane)<tokyo::joint,"off lane");
                check(edge<=gate.halfWidth+tokyo::joint,"canopy inside the open lane");
            }
            race.now.streetMarks[i]={run::Result::hit,gate.frame};
            reach(gate.frame+config::link*config::hz/config::takeSpeed);
            check(std::abs(body.local[3].x-lane)>=config::link-tokyo::joint,"no release");
            walkers.place(scene,race,tokyo::finishFrame);
            check(!body.visible,"stale actor");
            walkers.place(scene,race,0);
            check(!body.visible,"bad reset");
            ++index;
        }
    }
    std::cout<<"Both moving crossings, planted controls and release poses verified.\n";
}
