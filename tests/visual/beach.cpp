#include "world/streaming.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <iostream>

using namespace hmh;
namespace {
void require(bool yes) { if(!yes) throw std::runtime_error("Beach handoff"); }
void near(double a,double b) { require(std::abs(a-b)<temple::joint); }
double frameAt(double d) {
    return config::hz*(d/config::takeSpeed+config::rampSteps/(2*config::cadence));
}
}

int main(int argc,char** argv) {
    require(argc==2);
    const std::filesystem::path root(argv[1]);
    engine::render::Scene scene;
    world::Passage path;
    path.prepare(scene,root/"temple.pack");
    path.prepareSand(scene,root/"sahara.pack");
    const auto tok=unsigned(scene.nodes.size());
    path.prepareCity(scene,root/"tokyo.pack");
    const auto start=unsigned(scene.nodes.size());
    path.prepareBeach(scene,root/"miami.pack");
    require(path.five() && path.beach(start) && !path.city(start) && !path.beach(start-1));
    bool rejected=false;
    try { path.place(scene,run::Race(config::seed,run::Route::tokyo),0); }
    catch(const std::logic_error&){rejected=true;}
    require(rejected);
    for(const auto& d:scene.draws)
        require(path.beach(d.node)==scene.materials.at(d.material).name.starts_with("Tide "));
    const auto lookup=[&](std::string name)->const auto& {
        auto it=std::ranges::find(scene.nodes.begin()+start,scene.nodes.end(),name,&engine::render::Node::name);
        require(it!=scene.nodes.end());
        return *it;
    };
    const auto* nodes=scene.nodes.data();
    const auto* draws=scene.draws.data();
    for(auto seed:{config::seed,config::seed+1}) {
        run::Race race(seed,run::Route::miami);
        for(double d:{sahara::start,tokyo::end,miami::start,miami::start+config::chunkMetres,
                      miami::end,miami::last,tokyo::end}) {
            path.place(scene,race,frameAt(d)+1);
            require(scene.nodes[tok].visible==(d>=tokyo::start && d<miami::end));
            require(scene.nodes[start].visible==(d>=miami::start));
            require(scene.nodes.data()==nodes && scene.draws.data()==draws);
        }
        unsigned fleet=0;
        for(unsigned i=0;i<miami::gates.size();++i) {
            const auto& gate=miami::gates[i];
            const auto& prop=lookup("Gate-"+std::to_string(i));
            const double x=race.lateral(run::Race::shore+i);
            const auto cue=gate.frame-gate.signal.frames;
            const auto offshore=path.gust(race,i,cue-gate.signal.frames);
            const auto before=path.gust(race,i,cue-1);
            const auto during=path.gust(race,i,cue+1);
            require(offshore[3].x>before[3].x && before[3].x>miami::fromWater);
            require(during[3].x<miami::fromWater && during[3].x>x);
            if(gate.hazard==miami::Hazard::cooler || gate.hazard==miami::Hazard::boards)
                near(offshore[3].y,miami::water);
            path.place(scene,race,cue);
            near(prop.local[3].x,miami::fromWater);
            for(auto dz:{-run::rules::front-gate.halfDepth,0.,gate.halfDepth}) {
                path.place(scene,race,frameAt(gate.metres+dz));
                require(prop.visible);
                near(prop.local[3].x,x);
                near(prop.local[3].z,dz);
                near(prop.local[3].y,gate.hazard==miami::Hazard::banner ? miami::underside : 0.);
                near(glm::determinant(prop.local),1);
            }
            race.now.beachMarks[i]={run::Result::hit,gate.frame};
            path.place(scene,race,frameAt(gate.metres+run::rules::front));
            if(x!=0) near(std::abs(prop.local[3].x),std::abs(x)+config::link);
            if(gate.hazard!=miami::Hazard::breaker) continue;
            const auto& boat=lookup("Boat-"+std::to_string(fleet));
            const auto& foam=lookup("Spray-"+std::to_string(fleet));
            const double passage=gate.metres-miami::runup;
            for(auto offset:{-config::link,0.f,config::link}) {
                const double frame=frameAt(passage+offset);
                path.place(scene,race,frame);
                require(boat.visible && foam.visible && boat.local[3].x>=miami::abscissa);
                near(boat.local[3].z,offset*(1+miami::ratio));
                near(foam.local[3].x,boat.local[3].x);
                near(foam.local[3].z,boat.local[3].z);
                near(foam.local[3].y,miami::water);
                const auto pose=boat.local;
                path.place(scene,race,0);
                path.place(scene,race,frame);
                require(boat.local==pose);
            }
            ++fleet;
        }
    }
    std::cout<<"Tokyo and Miami Beach share one shot\n";
}
