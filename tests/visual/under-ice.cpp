#include "input/review.hpp"
#include "core/course.hpp"
#include "render/review.hpp"
#include "render/gi/ice.hpp"
#include "hair/air.hpp"
#include "density.hpp"
#include "worker.hpp"
#include "display.hpp"
#include <algorithm>
#include <iostream>
#include <source_location>

using namespace hmh;
namespace {
void check(bool ok,const std::source_location& at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Under ice at line "+std::to_string(at.line()));
}
void near(double a,double b) { check(std::abs(a-b)<polar::joint); }
}

int main(int argc,char** argv) {
    check(argc==2);
    using namespace polar;
    namespace light=gi::frost;
    Track track(false);
    Review view(track,argv[1],true,true,density::performance,false,false,false,false,false,false,true);
    auto& scene=track.scene;
    probe::Isolated worker(argv[1],density::performance);
    check(view.ice && view.river && view.passage.eight() && view.passage.seven());
    const auto& field=scene.textures.at(view.shelfLight);
    check(field.bytes.size()==light::accessBytes);
    const auto material=[&](const char* label) {
        auto it=std::ranges::find(scene.materials,label,&engine::render::Material::name);
        check(it!=scene.materials.end());
        return *it;
    };
    const auto mirror=material("Polar Fjord");
    check(scene.textures.at(mirror.albedo).bytes.size()==light::imageBytes);
    check(scene.textures.at(mirror.normal).bytes.size()==3*gi::cirrus::size);
    for(auto name:{"Polar Firn","Polar Blue","Polar Rime","Polar Glaze"}) {
        const auto m=material(name);
        check(unsigned(m.orm)==view.shelfLight && m.normal>=0 && m.albedo>=0);
    }
    auto find=[&](std::string name) {
        auto it=std::ranges::find(scene.nodes,name,&engine::render::Node::name);
        check(it!=scene.nodes.end());
        return unsigned(it-scene.nodes.begin());
    };
    const auto slab=find("Tower-0"),leaf=find("Leaf-0"),spray=find("Punch-0");
    const auto* vertices=scene.vertices.data();
    const auto* draws=scene.draws.data();
    const auto* maps=scene.textures.data();
    constexpr float aspect=float(config::width)/config::height;
    check(view.passage.onIce(slab) && view.passage.onNeva(leaf));
    for(unsigned pass=0;pass<3;++pass) {
        const bool hand=pass==1;
        view.restart(config::seed+pass,hand,false,pass!=0);
        const auto& race=*view.race;
        check(race.ice && race.practice==(pass!=0));
        check(race.now.next==(pass ? run::Race::shelf : 0u));
        const auto wind=[&](double at) { return hair::draft(at-config::link,race); };
        near(wind(end).x,-crosswind);
        near(glm::length(wind(deep)),0);
        near(wind(crack).y,updraft);
        near(wind(crack).x,-2*crosswind);
        for(unsigned i=0;i<gates.size();++i) if(gates[i].hazard==Hazard::powder) {
            const auto p=wind(gates[i].metres);
            near(p.y,updraft);
            near(p.x,std::copysign(crosswind,race.lateral(run::Race::shelf+i)));
        }
        bool overlap=false,bent=false,hit=false;
        unsigned checked=0,shaded=0;
        double next=0;
        float low=studio::pupil::dark,high=studio::pupil::bright;
        while(race.now.finish==run::Finish::live) {
            const auto frame=view.advance(1./config::hz,input::demo(race));
            const auto d=distanceAt(frame);
            const auto event=checked<gates.size() && d>=gates[checked].metres;
            if(d<next && !event && race.now.finish==run::Finish::live) continue;
            next=d+(d<start ? config::chunkMetres : config::link);
            const auto eye=view.place(frame,{.right=hand},aspect,pass ? probe::defer : nullptr);
            if(pass) {
                worker.deliver();
                view.finish();
            }
            check(eye.project(view.grip).has_value());
            check(scene.nodes[leaf].visible==(d>=neva::start && d<end));
            check(scene.nodes[slab].visible==(d>=start));
            check(draws==scene.draws.data() && vertices==scene.vertices.data() && maps==scene.textures.data());
            overlap|=scene.nodes[leaf].visible && scene.nodes[slab].visible;
            if(d<=end) continue;
            const auto sun=glm::mat3(glm::transpose(world::ShelfFrame(d).view()))*light::key(d);
            near(glm::distance(sun,glm::normalize(light::sun)),0);
            const auto pupil=view.pupil.at(frame);
            low=std::min(low,pupil);
            high=std::max(high,pupil);
            check(pupil>=studio::pupil::bright && pupil<=studio::pupil::dark);
            check(view.gripShade==light::shade(0,field.bytes,view.grip,d));
            shaded+=view.faceShade>0 || view.gripShade>0;
            hit|=scene.nodes[spray].visible;
            bent|=d>turn && d<straight;
            checked+=event;
        }
        std::cout<<"Eight sets, pass "<<pass<<", pupil "<<low<<".."<<high
                 <<", shade "<<shaded<<", gates "<<checked<<'\n';
        check(overlap && bent && hit && low<high && checked==gates.size());
        check(race.now.finish==run::Finish::won && race.now.next==race.count());
        check(!scene.nodes[leaf].visible && scene.nodes[slab].visible && !scene.nodes[spray].visible);
    }
    view.restart(config::seed,false);
    view.place(0,{},aspect);
    check(!scene.nodes[leaf].visible && !scene.nodes[slab].visible);
}
