#include "world/streaming.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <source_location>

using namespace hmh;
using namespace neva;
namespace {
void require(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("White Night at "+std::to_string(at.line()));
}
void near(double a,double b,std::source_location at=std::source_location::current()) {
    if(std::abs(a-b)>=joint) std::cerr<<a<<" / "<<b<<" at "<<at.line()<<'\n';
    require(std::abs(a-b)<joint,at);
}
double frameAt(double m) {
    return config::hz*(m/config::takeSpeed+config::rampSteps/(2*config::cadence));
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
    path.prepareBeach(scene,root/"miami.pack");
    const auto creek=scene.nodes.size();
    path.prepareCreek(scene,root/"australia.pack");
    const auto first=unsigned(scene.nodes.size());
    path.prepareNeva(scene,root/"neva.pack");
    require(path.seven() && path.onNeva(first) && !path.onNeva(first-1));
    require(!path.onNeva(unsigned(scene.nodes.size())));
    for(const auto& d:scene.draws)
        require(path.onNeva(d.node)==scene.materials.at(d.material).name.starts_with("Neva "));
    const auto lookup=[&](std::string name)->const auto& {
        auto it=std::ranges::find(scene.nodes.begin()+first,scene.nodes.end(),name,&engine::render::Node::name);
        require(it!=scene.nodes.end());
        return *it;
    };
    const auto* nodes=scene.nodes.data();
    const auto* draws=scene.draws.data();
    bool flipped=false;
    for(auto seed:{config::seed,config::seed+1}) {
        run::Race race(seed,run::Route::neva);
        const auto place=[&](double m) {path.place(scene,race,frameAt(m));};
        for(auto m:{australia::end,start+joint,start+config::chunkMetres,end+joint,last,australia::end}) {
            place(m);
            require(scene.nodes[creek].visible==(m<end));
            require(lookup("Water-0").visible==(m>=start));
            require(scene.nodes.data()==nodes && scene.draws.data()==draws);
        }
        const auto heelAt=[&](double m) {
            place(m);
            const auto& leaf=lookup("Leaf-0");
            const auto fixed=glm::inverse(world::PierFrame(m).view())*glm::dmat4(leaf.local);
            const auto tip=fixed*glm::dvec4(span/2,0,0,1);
            return std::pair{fixed[3],tip};
        };
        const auto [pivot,tip]=heelAt(start+joint);
        const auto [final,high]=heelAt(last);
        near(glm::distance(pivot,final),0);
        near(high.y-final.y,std::sin(glm::radians(leaf+lift))*span/2);
        require(high.y>tip.y);
        for(double s=steps;s<=straight;s+=config::link) {
            const auto frame=world::PierFrame(s);
            const auto centre=frame.view()*glm::dvec4(frame.centre,1);
            near(glm::length(glm::dvec3(centre)),0);
            const auto next=frame.view()*glm::dvec4(world::PierFrame(s+joint).centre,1);
            near(next.x/joint,0);
            near(next.z/joint,-1);
        }
        for(unsigned i=0;i<gates.size();++i) {
            const auto& item=gates[i];
            place(item.metres);
            const auto& node=lookup("Gate-"+std::to_string(i));
            require(node.visible);
            const auto u=race.lateral(run::Race::pier+i);
            flipped|=u!=item.x;
            near(node.local[3].x,u);
            near(node.local[3].z,0);
            near(node.local[3].y,item.hazard==Hazard::ball ? ball :
                 item.hazard==Hazard::hinge ? sole+buoy : 0.);
            if(item.hazard==Hazard::tripod) {
                const auto& camera=lookup("Camera-"+std::to_string(i));
                require(camera.visible && camera.local[3]==node.local[3]);
                place(item.metres-opening);
                require(glm::length(node.local[0])<1);
            }
        }
        const auto& orb=lookup("Gate-4");
        const auto& paw=lookup("Paw-1");
        place(gates[4].metres-wind);
        const auto tucked=paw.local[0].y;
        near(orb.local[3].x,seat);
        place(gates[4].metres-toss);
        require(paw.local[0].y<tucked && orb.local[3].x<seat);
        // The jump station sits lower than the advancing camera at the first bounce.
        near(orb.local[3].y,ball+world::PierFrame(gates[4].metres).centre.y-
             world::PierFrame(gates[4].metres-toss).centre.y);
        const auto at=gates[4].metres;
        for(double m:{world::Copper::releaseAt(),at-toss,at-skip,at,at+skip}) {
            place(m);
            const auto p=world::PierFrame(m).view()*glm::dvec4(world::Copper::point(m),1);
            near(glm::distance(glm::dvec3(p),glm::dvec3(orb.local[3])),0);
        }
        const auto dropAt=world::Copper::splashAt();
        place(dropAt-joint);
        require(!lookup("Dimple-0").visible);
        place(dropAt+joint);
        const auto& ring=lookup("Dimple-0");
        require(ring.visible);
        const auto waterPoint=world::PierFrame(dropAt+joint).view()*glm::dvec4(world::Copper::point(dropAt),1);
        near(glm::distance(glm::dvec3(waterPoint),glm::dvec3(ring.local[3])),0);
        place(impact-heat);
        require(lookup("Asteroid-0").visible && !lookup("Wash-0").visible);
        place(impact+rise);
        const auto& cresting=lookup("Burst-0");
        const auto& ship=lookup("Launch-0");
        const auto column=cresting.local,launch=ship.local;
        require(!lookup("Asteroid-0").visible && cresting.visible && lookup("Wash-0").visible);
        place(crest);
        require(launch!=ship.local && column!=cresting.local);
        const auto& gate=lookup("Gate-9");
        const auto& comb=lookup("Comb--1");
        near(glm::distance(gate.local[3],comb.local[3]),0);
        require(lookup("Spray-1").visible && lookup("Spray--1").visible);
        place(last);
        require(!cresting.visible && !lookup("Wash-0").visible && !lookup("Spray-1").visible);
        place(impact+rise);
        require(cresting.local==column && ship.local==launch);
        place(impact+rise);
        require(cresting.local==column && ship.local==launch);
    }
    require(flipped);
}
