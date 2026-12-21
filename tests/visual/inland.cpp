#include "input/review.hpp"
#include "core/course.hpp"
#include "render/review.hpp"
#include "render/gi/inland.hpp"
#include "hair/air.hpp"
#include "density.hpp"
#include "display.hpp"
#include <iostream>
#include <source_location>

using namespace hmh;
namespace {
void check(bool ok,const std::source_location& at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Stock route at line "+std::to_string(at.line()));
}
void near(double a,double b) {check(std::abs(a-b)<australia::joint);}
}
int main(int argc,char** argv) {
    check(argc==2);
    Track track(false);
    Review view(track,argv[1],true,true,density::performance,true,true,true,true,true);
    auto& scene=track.scene;
    auto find=[&](std::string label) {
        auto it=std::ranges::find(scene.nodes,label,&engine::render::Node::name);
        check(it!=scene.nodes.end());
        return unsigned(it-scene.nodes.begin());
    };
    const auto boat=find("Boat-0"),pump=find("Pump-0");
    const std::array bodies{find("Bound 0"),find("Bound 1")};
    unsigned beds=0;
    for(const auto& draw:scene.draws) {
        const auto& name=scene.nodes.at(draw.node).name;
        const auto& material=scene.materials.at(draw.material).name;
        check(material!="Ember Wick");
        if(name.starts_with("Fire-") && material=="Ember Timber") ++beds;
    }
    check(beds==4);
    const auto* draws=scene.draws.data();
    const auto* vertices=scene.vertices.data();
    constexpr float aspect=float(config::width)/config::height;
    check(view.inland && view.passage.six() && view.passage.bush(pump));
    check(view.passage.beach(boat) && scene.textures[view.dry].name=="Ember sunlight");
    for(unsigned pass=0;pass<3;++pass) {
        using namespace australia;
        const bool hand=pass==1;
        view.restart(config::seed+pass,hand,false,pass!=0);
        const auto& race=*view.race;
        check(race.inland && race.practice==(pass!=0));
        check(race.now.next==(pass ? run::Race::creek : 0u));
        bool overlap=false,shade=false;
        unsigned checked=0,mob=0,front=0;
        double next=0;
        float low=studio::pupil::dark,high=studio::pupil::bright;
        while(race.now.finish==run::Finish::live) {
            const auto frame=view.advance(1./config::hz,input::demo(race));
            const auto d=distanceAt(frame);
            const auto event=checked<gates.size() && d>=gates[checked].metres;
            if(d<next && !event && race.now.finish==run::Finish::live) continue;
            next=d+(d<miami::start ? config::chunkMetres : config::link);
            const auto eye=view.place(frame,{.right=hand},aspect);
            check(eye.project(view.grip).has_value());
            check(scene.nodes[pump].visible==(d>=start));
            check(scene.nodes[boat].visible==(d>=miami::start && d<end));
            overlap|=scene.nodes[pump].visible && scene.nodes[boat].visible;
            check(draws==scene.draws.data() && vertices==scene.vertices.data());
            if(d<end) continue;
            const auto pupil=view.pupil.at(frame);
            low=std::min(low,pupil);
            high=std::max(high,pupil);
            check(pupil>=studio::pupil::bright && pupil<=studio::pupil::dark);
            shade|=view.faceShade>0 && view.gripShade>0;
            if(!event) continue;
            const auto& gate=gates[checked];
            const auto x=race.lateral(run::Race::creek+checked++);
            const auto wind=hair::draft(gate.metres-config::link,true,true,true,true);
            near(wind.x,-crosswind);
            if(gate.hazard==Hazard::fire) {
                near(wind.y,updraft);
                const auto& contact=scene.nodes[draws[front++].node].world;
                near(contact[0].x,flameSpan/2);
                near(contact[1].y,bandDepth/4);
                near(std::abs(x),flameSpan/2);
                const auto p=contact[3];
                near(p.z,d-gate.metres);
                near(p.x,x);
            } else near(wind.y,0);
            if(gate.hazard==Hazard::mob) {
                const auto& body=scene.nodes[bodies[mob++]];
                check(body.visible);
                near(body.local[3].x,x);
                glm::vec3 feet;
                float half,r;
                for(unsigned i=0;i<members;++i) {
                    check(view.mobs.contact(scene,i,feet,half,r));
                    check(half>=r && r>0);
                    check(feet.y-r<=joint);
                }
            }
        }
        check(overlap && shade && low<high && checked==gates.size() && mob==2 && front==2);
        check(race.now.finish==run::Finish::won && race.now.next==race.count());
        check(!scene.nodes[boat].visible && scene.nodes[pump].visible);
        std::cout<<"Six sets, pass "<<pass<<", pupil "<<low<<".."<<high<<'\n';
    }
    view.restart(config::seed,false);
    view.place(0,{},aspect);
    check(!scene.nodes[pump].visible && !scene.nodes[boat].visible);
    for(auto id:bodies) check(!scene.nodes[id].visible);
}
