#include "world/streaming.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <iostream>

using namespace hmh;
namespace {
void require(bool yes) { if(!yes) throw std::runtime_error("Ember Creek handoff"); }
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
    path.prepareCity(scene,root/"tokyo.pack");
    const auto shore=unsigned(scene.nodes.size());
    path.prepareBeach(scene,root/"miami.pack");
    const auto start=unsigned(scene.nodes.size());
    path.prepareCreek(scene,root/"australia.pack");
    require(path.six() && path.bush(start) && !path.beach(start) && !path.bush(start-1));
    bool rejected=false;
    try { path.place(scene,run::Race(config::seed,run::Route::miami),0); }
    catch(const std::logic_error&){rejected=true;}
    require(rejected);
    for(const auto& d:scene.draws)
        require(path.bush(d.node)==scene.materials.at(d.material).name.starts_with("Ember "));
    const auto lookup=[&](std::string name)->const auto& {
        auto it=std::ranges::find(scene.nodes.begin()+start,scene.nodes.end(),name,&engine::render::Node::name);
        require(it!=scene.nodes.end());
        return *it;
    };
    const auto* nodes=scene.nodes.data();
    const auto* draws=scene.draws.data();
    for(auto seed:{config::seed,config::seed+1}) {
        run::Race race(seed,run::Route::australia);
        for(double d:{miami::end,australia::start,australia::start+config::chunkMetres,
                      australia::end,australia::last,miami::end}) {
            path.place(scene,race,frameAt(d)+1);
            require(scene.nodes[shore].visible==(d>=miami::start && d<australia::end));
            require(scene.nodes[start].visible==(d>=australia::start));
            require(scene.nodes.data()==nodes && scene.draws.data()==draws);
        }
        const auto& fan=lookup("Pump-0");
        const auto& gum=lookup("Crown-0");
        const auto f=frameAt(australia::end);
        path.place(scene,race,f);
        const auto first=fan.local,leaves=gum.local;
        path.place(scene,race,f+config::hz*australia::turn/2);
        near(glm::length(fan.local[0]+first[0]),0);
        near(glm::length(fan.local[2]-first[2]),0);
        near(fan.local[3].x,first[3].x);
        near(fan.local[3].y,first[3].y);
        require(gum.local[0]!=leaves[0]);
        path.place(scene,race,f);
        require(fan.local==first && gum.local==leaves);
        for(unsigned i=0;i<australia::gates.size();++i) {
            using namespace australia;
            const auto& gate=gates[i];
            const auto& prop=lookup("Gate-"+std::to_string(i));
            const double x=race.lateral(run::Race::creek+i);
            const bool rolls=gate.hazard==Hazard::stone;
            for(auto dz:{-run::rules::front-gate.halfDepth,0.,gate.halfDepth}) {
                path.place(scene,race,frameAt(gate.metres+dz));
                require(prop.visible);
                near(prop.local[3].x,x);
                near(prop.local[3].y,rolls ? stoneRadius : gate.hazard==Hazard::bough ? underside : 0.);
                near(prop.local[3].z,dz*(rolls ? 1+quay::rollFraction : 1));
                if(gate.hazard==Hazard::mob) require(prop.local[0].x*x>0);
                if(gate.hazard==Hazard::fire) for(const auto side:{-1,1}) {
                    const auto& wing=lookup("Fire-"+std::to_string(i)+"-"+std::to_string(side));
                    near(wing.local[3].x*side-(fireline-flameSpan)/2,flameSpan);
                    near(wing.local[3].z,dz);
                }
            }
        }
    }
}
