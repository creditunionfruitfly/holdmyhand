#include "world/airspace.hpp"
#include "flight-blocking.hpp"
#include <engine/assets/pack.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <iostream>
#include <source_location>
#include <stdexcept>

using namespace hmh;
using namespace flight;
namespace {
using namespace flight::motion;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Airspace "+std::to_string(at.line()));
}
void near(double a,double b,std::source_location at=std::source_location::current()) {
    if(std::abs(a-b)>=tolerance) std::cerr<<at.line()<<" got "<<a<<" expected "<<b<<"\n";
    check(std::abs(a-b)<tolerance,at);
}
double at(double m) { return config::hz*(m/config::takeSpeed+config::rampSteps/(2*config::cadence)); }
}

int main(int argc,char** argv) {
    check(argc==2);
    auto scene=engine::assets::loadScene(argv[1],{.validateSurface=true});
    const auto root=[&](const std::string& name)->auto& {
        auto it=std::ranges::find(scene.nodes,name,&engine::render::Node::name);
        check(it!=scene.nodes.end());
        return *it;
    };
    auto rejected=[&] {
        world::Airspace broken;
        try { broken.prepare(scene,0); }
        catch(const std::runtime_error&) { check(!broken.ready());return; }
        check(false);
    };
    auto& firstRoot=root("Lift-0");
    const auto old=firstRoot.local;
    firstRoot.local[3].x+=float(config::link);
    rejected();
    firstRoot.local=old;
    const auto flyer=std::ranges::find(gates,Hazard::flyer,&Gate::hazard)-gates.begin();
    auto& mask=root("Mask-"+std::to_string(flyer));
    std::string bad="Lift-0";
    std::swap(bad,mask.name);rejected();std::swap(bad,mask.name);
    world::Airspace set;
    set.prepare(scene,0);
    const auto size=unsigned(scene.nodes.size());
    check(set.ready() && set.contains(0) && !set.contains(size) && !set.station(size));
    const auto* nodes=scene.nodes.data();
    const auto* storage=scene.vertices.data();
    bool mirrored=false,native=false;
    for(unsigned n=0;n<gates.size();++n) {
        run::Race race(config::seed+n,run::Route::returnDive);
        const auto place=[&](double m){set.place(scene,race,at(m));};
        const auto visible=[&] {return std::ranges::any_of(scene.nodes,[](auto& a){return a.visible;});};
        place(start-tolerance);check(!visible());
        place(start+tolerance);check(firstRoot.visible && !root("Collar-0").visible);
        place(dock-tolerance);check(root("Iris-0").visible && !root("Collar-0").visible);
        place(dock+tolerance);check(root("Iris-0").visible && root("Collar-0").visible);
        const auto fixed=root("Collar-0").local;
        near(root("Iris-0").local[3].z,fixed[3].z);
        const auto ring=root("Crown-0").local;
        place(orbit+tolerance);
        check(!root("Iris-0").visible && root("Collar-0").visible);
        check(root("Collar-0").local[0]==fixed[0] && root("Crown-0").local[0]!=ring[0]);
        place(entry-tolerance);check(root("Cradle-0").visible);
        place(entry+tolerance);check(root("Cradle-0").visible && root("Lift-"+std::to_string(first+second)).visible);
        place(clouds+tolerance);check(!root("Cradle-0").visible);
        place(acting::plant);check(!visible());
        for(unsigned i=0;i<gates.size();++i) {
            const auto& item=gates[i];
            const auto& node=root("Lift-"+std::to_string(i));
            const auto index=unsigned(&node-nodes);
            check(set.moving(index));
            check(set.station(index)==(i>=first && i<first+second));
            const auto lane=race.lateral(run::Race::sky+i);
            place(item.metres);
            check(node.visible);
            const auto p=node.local[3];
            near(p.z,0);
            near(p.x,lane ? lane+std::copysign(clearance,lane) : 0);
            if(lane) {
                native|=lane==item.x;
                mirrored|=lane!=item.x;
            } else near(p.y,item.signal.cue==run::Cue::jump ? low : underside);
            const auto keep=node.local;
            place(last);check(!node.visible);
            place(item.metres);
            check(node.local==keep);
            race.now.airMarks[i]={run::Result::hit,at(item.metres-run::rules::front)};
            place(item.metres);
            near(glm::distance(glm::vec3(node.local[3]),glm::vec3(p)),config::link);
            race.now.airMarks[i]={};
            place(item.metres-peel);
            near(node.local[3].x,lane);
        }
    }
    check(mirrored && native);
    check(nodes==scene.nodes.data() && storage==scene.vertices.data());
    std::cout<<size<<" roots, "<<gates.size()<<" contacts, both directions and intact rewind\n";
}
