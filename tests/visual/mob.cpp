#include "render/mobs.hpp"
#include "audio/creek.hpp"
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
    const std::filesystem::path stages(argv[1]);
    scene=engine::assets::loadScene(stages/"australia.pack",{.validateSurface=true});
    const auto maps=scene.textures.size();
    const auto first=unsigned(scene.nodes.size());
    std::vector<audio::Cue> sheet;
    audio::creek::schedule(sheet);
    Mobs mobs;
    mobs.load(scene,stages);
    check(scene.textures.size()==maps && scene.nodes.size()==first+2,"expected two groups sharing maps");
    const auto* vertices=scene.vertices.data();
    const auto count=scene.vertices.size();
    for(unsigned i=0;i<std::size(australia::pumps);++i) {
        const auto name="Pump-"+std::to_string(i);
        const auto it=std::ranges::find(scene.nodes,name,&engine::render::Node::name);
        const auto& hub=australia::pumps[i];
        check(it!=scene.nodes.end(),"missing pump");
        const glm::vec3 anchor(hub.x,hub.y,-hub.metres);
        check(glm::distance(glm::vec3(it->local[3]),anchor)<australia::joint,"sound off spindle");
    }
    std::array<unsigned,australia::gates.size()> lanes{};
    // Chunks flip independently. Sweep the same seeds as the gameplay
    // trials until the actual crossing marks have exercised both signs.
    const auto complete=[&] {
        for(unsigned i=0;i<lanes.size();++i)
            if(australia::gates[i].hazard==australia::Hazard::mob && lanes[i]!=3) return false;
        return true;
    };
    for(unsigned trial=0;trial<=lanes.size() && !complete();++trial) {
        run::Race race(config::seed+trial,run::Route::australia);
        unsigned id=first;
        for(unsigned i=0;i<australia::gates.size();++i) {
            using namespace australia;
            const auto& gate=gates[i];
            if(gate.hazard!=Hazard::mob) continue;
            const auto lane=race.lateral(run::Race::creek+i);
            lanes[i]|=lane>0 ? 1u : 2u;
            auto& body=scene.nodes.at(id);
            check(mobs.contains(id) && !mobs.contains(first-1),"batch range");
            const auto it=std::ranges::find_if(scene.draws,[&](auto& d) {
                return d.node==id && scene.materials[d.material].name=="Mob Fur";
            });
            check(it!=scene.draws.end(),"no coat");
            const auto& material=scene.materials[it->material];
            check(material.albedo>=0 && material.normal>=0 && material.orm>=0 && material.doubleSided,"maps");
            auto pose=[&](double f) {
                mobs.place(scene,race,f);
                check(body.visible && vertices==scene.vertices.data() && scene.vertices.size()==count,"lost actor");
                check(std::abs(body.local[3].z-distanceAt(f)+gate.metres)<joint,"origin drift");
                check(std::abs(body.local[3].x-lane)<joint && body.local[2].x*lane>0,"wrong lane");
                return it->maximum.z;
            };
            const auto land=gate.frame-ready*gate.signal.frames;
            // Exercise the generated cue in the real skin at that sample.
            // The two feet strike together, leaving one source between
            // them. Ignore propagation here, which belongs at the ear.
            unsigned sounded=0;
            for(const auto& cue:sheet) {
                if(cue.crossing!=run::Race::creek+i) continue;
                const double f=double(cue.sample)/audio::stride;
                const auto& mark=contacts[cue.flight];
                check(std::abs((land-landing+mark.tick)-f)<=1./audio::stride,"early strike");
                pose(f);
                const auto at=distanceAt(f);
                auto source=audio::creek::position(race,cue,f,at);
                source.z+=float(at);
                bool found=false;
                for(unsigned k=0;k<members;++k) {
                    glm::vec3 pair;
                    float half,r;
                    check(mobs.contact(scene,k,pair,half,r),"missing feet");
                    if(std::abs(pair.z-source.z)<=half+joint && std::abs(pair.x-source.x)<=r+joint &&
                       pair.y-r<=joint) found=true;
                }
                check(found,"impact outside paired feet");
                ++sounded;
            }
            check(sounded==std::ranges::count(contacts,id-first,&Touch::group),"missing footsteps");
            const auto wait=pose(land-landing);
            const auto mid=pose(land-period);
            const auto rest=pose(land);
            check(wait>mid && mid>rest,"missing stride");
            const auto tip=it->minimum.z;
            const auto foot=it->minimum.y;
            check(foot>=-mobDepth/2 && foot<joint,"foot height");
            for(double offset:{-run::rules::front-gate.halfDepth,0.,config::link+gate.halfDepth-joint}) {
                pose(gate.frame+offset*config::hz/config::takeSpeed);
                check(it->minimum.z>tip-joint && std::abs(it->maximum.z-rest)<joint,"feet moved");
                for(unsigned j=0;j<it->indexCount;++j) {
                    const auto p=vertices[scene.indices[it->firstIndex+j]].position;
                    if(std::abs(p.x)<=gate.halfDepth+config::link)
                        check(p.z<=-gate.halfWidth*2 || p.z>=-gate.halfWidth-joint,"wrong footprint");
                }
            }
            const auto hit=gate.frame-(run::rules::front+gate.halfDepth)*config::hz/config::takeSpeed;
            race.now.creekMarks[i]={run::Result::hit,hit};
            const auto outside=pose(hit+period);
            check(outside>rest+config::link,"failed escape");
            check(std::abs(it->minimum.z-tip)<joint,"moved unrelated animals");
            for(unsigned j=0;j<it->indexCount;++j) {
                const auto p=vertices[scene.indices[it->firstIndex+j]].position;
                if(p.z<config::link) continue;
                const auto away=glm::vec3(body.local*glm::vec4(p,1)-body.local[3]);
                check(away.x*lane>0 && away.z<-gate.halfDepth,"wrong escape direction");
            }
            race.now.creekMarks[i]={};
            check(std::abs(pose(land)-rest)<joint,"escape persists after rewind");
            mobs.place(scene,race,finishFrame);
            check(!body.visible,"stale actor");
            mobs.place(scene,race,0);
            check(!body.visible,"bad reset");
            ++id;
        }
    }
    check(complete(),"unseen lane");
    std::cout<<"Paired foot impacts, both lanes, spindle positions and escape verified.\n";
}
