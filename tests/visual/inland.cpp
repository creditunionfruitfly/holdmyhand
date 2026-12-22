#include "input/review.hpp"
#include "core/course.hpp"
#include "render/review.hpp"
#include "render/gi/inland.hpp"
#include "hair/air.hpp"
#include "density.hpp"
#include "worker.hpp"
#include "display.hpp"
#include <algorithm>
#include <iostream>
#include <span>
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
    probe::Isolated worker(argv[1],density::performance);
    auto find=[&](std::string label) {
        auto it=std::ranges::find(scene.nodes,label,&engine::render::Node::name);
        check(it!=scene.nodes.end());
        return unsigned(it-scene.nodes.begin());
    };
    const auto boat=find("Boat-0"),pump=find("Pump-0");
    const std::array bodies{find("Bound 0"),find("Bound 1")};
    unsigned beds=0;
    auto firstMob=unsigned(scene.vertices.size());
    for(const auto& draw:scene.draws) {
        const auto& name=scene.nodes.at(draw.node).name;
        const auto& material=scene.materials.at(draw.material).name;
        if(view.mobs.contains(draw.node)) {
            const auto indices=std::span(scene.indices).subspan(draw.firstIndex,draw.indexCount);
            firstMob=std::min(firstMob,std::ranges::min(indices));
        }
        check(material!="Ember Wick");
        if(name.starts_with("Fire-") && material=="Ember Timber") ++beds;
    }
    check(beds==4);
    const auto firstWalker=view.walkers.firstVertex();
    check(firstWalker<firstMob && firstMob<scene.vertices.size());
    const auto bytes=sizeof(scene.vertices.front());
    std::cout<<"Resident crowd bytes "<<(firstMob-firstWalker)*bytes
             <<", foreground "<<(firstWalker-scene.deform.firstVertex)*bytes
             <<", both groups "<<(scene.vertices.size()-firstMob)*bytes<<'\n';
    const auto* draws=scene.draws.data();
    const auto* vertices=scene.vertices.data();
    constexpr float aspect=float(config::width)/config::height;
    check(view.inland && view.passage.six() && view.passage.bush(pump));
    check(view.passage.beach(boat) && scene.textures[view.dry].name=="Ember sunlight");
    const auto lastLine=std::find_if(tokyo::gates.rbegin(),tokyo::gates.rend(),
        [](auto& g){return g.hazard==tokyo::Hazard::crowd;});
    check(lastLine!=tokyo::gates.rend());
    bool crowdOnly=false;
    for(unsigned pass=0;pass<3;++pass) {
        using namespace australia;
        const bool hand=pass==1;
        view.restart(config::seed+pass,hand,false,pass!=0);
        const auto& race=*view.race;
        check(race.inland && race.practice==(pass!=0));
        check(race.now.next==(pass ? run::Race::creek : 0u));
        bool overlap=false,shade=false,changedMob=false;
        unsigned checked=0,mob=0,front=0;
        double next=0;
        float low=studio::pupil::dark,high=studio::pupil::bright;
        while(race.now.finish==run::Finish::live) {
            const auto frame=view.advance(1./config::hz,input::demo(race));
            const auto d=distanceAt(frame);
            const auto event=checked<gates.size() && d>=gates[checked].metres;
            const bool line=!pass && !crowdOnly && d>=lastLine->metres;
            if(d<next && !event && !line && race.now.finish==run::Finish::live) continue;
            next=d+(d<miami::start ? config::chunkMetres : config::link);
            const auto revision=scene.deform.revision;
            const bool async=pass || line;
            const auto eye=view.place(frame,{.right=hand},aspect,async ? probe::defer : nullptr);
            if(async) {
                worker.deliver();
                view.finish();
            }
            check(eye.project(view.grip).has_value());
            check(scene.nodes[pump].visible==(d>=start));
            check(scene.nodes[boat].visible==(d>=miami::start && d<end));
            overlap|=scene.nodes[pump].visible && scene.nodes[boat].visible;
            check(draws==scene.draws.data() && vertices==scene.vertices.data());
            if(line) {
                // While only the second Tokyo group moves, submit the two
                // neighbouring lines with the pair. Leave both mobs resident.
                const auto& log=scene.deform;
                check(log.recorded==log.revision && log.revision>revision);
                for(auto r=revision+1;r<=log.revision;++r) {
                    const auto range=log.history[log.index(r)];
                    check(range.count && range.firstVertex+range.count<=firstMob);
                    crowdOnly|=range.firstVertex==log.firstVertex &&
                               range.firstVertex+range.count==firstMob;
                }
                check(crowdOnly);
            }
            if(d<end) continue;
            // The Tokyo batches sit between the two hands and the mobs.
            // No change range may bridge those idle vertices in Australia.
            const auto& log=scene.deform;
            check(log.recorded==log.revision && log.revision>revision);
            for(auto r=revision+1;r<=log.revision;++r) {
                const auto range=log.history[log.index(r)];
                check(range.count && range.firstVertex+range.count<=scene.vertices.size());
                check(range.firstVertex>=firstMob || range.firstVertex+range.count<=firstWalker);
                changedMob|=range.firstVertex>=firstMob;
            }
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
        check(overlap && shade && changedMob && low<high && checked==gates.size() && mob==2 && front==2);
        check(race.now.finish==run::Finish::won && race.now.next==race.count());
        check(!scene.nodes[boat].visible && scene.nodes[pump].visible);
        std::cout<<"Six sets, pass "<<pass<<", pupil "<<low<<".."<<high<<'\n';
    }
    check(crowdOnly);
    view.restart(config::seed,false);
    view.place(0,{},aspect);
    check(!scene.nodes[pump].visible && !scene.nodes[boat].visible);
    for(auto id:bodies) check(!scene.nodes[id].visible);
}
