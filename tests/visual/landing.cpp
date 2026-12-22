#include "input/review.hpp"
#include "core/course.hpp"
#include "render/review.hpp"
#include "render/gi/white.hpp"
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
    if(!ok) throw std::runtime_error("June light at line "+std::to_string(at.line()));
}
void near(double a,double b) { check(std::abs(a-b)<neva::joint); }
}

int main(int argc,char** argv) {
    check(argc==2);
    using namespace neva;
    namespace light=gi::night;
    Track track(false);
    Review view(track,argv[1],true,true,density::performance,false,false,false,false,false,true);
    auto& scene=track.scene;
    probe::Isolated worker(argv[1],density::performance);
    check(view.river && view.inland && view.passage.seven() && view.passage.six());
    const auto& field=scene.textures.at(view.quayLight);
    check(field.bytes.size()==light::accessBytes);
    const auto material=[&](const char* label) {
        auto it=std::ranges::find(scene.materials,label,&engine::render::Material::name);
        check(it!=scene.materials.end());
        return *it;
    };
    const auto channel=material("Neva River");
    check(material("Neva Beacon").emissive==light::beacon);
    for(const auto& draw:scene.draws) {
        const auto& root=scene.nodes[draw.node].name;
        if(!root.starts_with("Leaf-")) continue;
        const auto& m=scene.materials[draw.material];
        if(m.name=="Neva Pearl") check(m.emissive==light::truss);
        if(m.name=="Neva Stone") check(m.emissive==light::blade);
        check(m.name!="Neva Core");
    }
    check(channel.normal==material("Heavens").normal && channel.normalScale==0);
    check(scene.textures.at(channel.albedo).bytes.size()==light::imageBytes);
    check(scene.textures.at(channel.normal).bytes.size()==2*gi::pearl::size);
    for(auto name:{"Neva Flags","Neva Copper","Neva Oak"}) {
        const auto m=material(name);
        check(unsigned(m.orm)==view.quayLight && m.normal>=0 && m.albedo>=0);
    }
    light::visit([&](auto from,auto at,auto) {
        check(from<4*light::total && at+3<view.field.rgba16f.size());
        check(view.field.rgba16f[at+3]==0x3c00);
    });
    auto find=[&](std::string name) {
        auto it=std::ranges::find(scene.nodes,name,&engine::render::Node::name);
        check(it!=scene.nodes.end());
        return unsigned(it-scene.nodes.begin());
    };
    const auto pump=find("Pump-0"),leaf=find("Leaf-0"),rockId=find("Asteroid-0");
    const auto* vertices=scene.vertices.data();
    const auto* draws=scene.draws.data();
    const auto* maps=scene.textures.data();
    constexpr float aspect=float(config::width)/config::height;
    check(view.passage.bush(pump) && view.passage.onNeva(leaf));
    check(light::shade(37,field.bytes,{},start)==37);
    const auto wind=hair::draft(crest-config::link,true,true,true,true,true);
    near(wind.x,-2*crosswind);
    near(wind.y,updraft);
    for(unsigned pass=0;pass<3;++pass) {
        const bool hand=pass==1;
        view.restart(config::seed+pass,hand,false,pass!=0);
        const auto& race=*view.race;
        check(race.river && race.practice==(pass!=0));
        check(race.now.next==(pass ? run::Race::pier : 0u));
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
            check(scene.nodes[pump].visible==(d>=australia::start && d<end));
            check(scene.nodes[leaf].visible==(d>=start));
            check(draws==scene.draws.data() && vertices==scene.vertices.data() && maps==scene.textures.data());
            overlap|=scene.nodes[pump].visible && scene.nodes[leaf].visible;
            if(d<=end) continue;
            const auto sun=glm::mat3(glm::transpose(world::PierFrame(d).view()))*light::key(d);
            near(glm::distance(sun,glm::normalize(light::sun)),0);
            const auto pupil=view.pupil.at(frame);
            low=std::min(low,pupil);
            high=std::max(high,pupil);
            check(pupil>=studio::pupil::bright && pupil<=studio::pupil::dark);
            check(view.gripShade==light::shade(0,field.bytes,view.grip,d));
            shaded+=view.faceShade>0 || view.gripShade>0;
            hit|=scene.nodes[rockId].visible;
            bent|=d>landing && d<straight;
            checked+=event;
        }
        std::cout<<"Seven sets, pass "<<pass<<", pupil "<<low<<".."<<high
                 <<", shade "<<shaded<<", gates "<<checked<<'\n';
        check(overlap && bent && hit && low<high && checked==gates.size());
        check(race.now.finish==run::Finish::won && race.now.next==race.count());
        check(!scene.nodes[pump].visible && scene.nodes[leaf].visible && !scene.nodes[rockId].visible);
    }
    view.restart(config::seed,false);
    view.place(0,{},aspect);
    check(!scene.nodes[pump].visible && !scene.nodes[leaf].visible);
}
