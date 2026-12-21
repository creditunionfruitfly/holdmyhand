#include "render/mobs.hpp"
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
    Mobs mobs;
    mobs.load(scene,stages);
    check(scene.textures.size()==maps && scene.nodes.size()==first+2,"expected two groups sharing maps");
    const auto* vertices=scene.vertices.data();
    const auto count=scene.vertices.size();
    for(const auto seed:{config::seed,config::seed+1}) {
        run::Race race(seed,run::Route::australia);
        unsigned id=first;
        for(unsigned i=0;i<australia::gates.size();++i) {
            using namespace australia;
            const auto& gate=gates[i];
            if(gate.hazard!=Hazard::mob) continue;
            const auto lane=race.lateral(run::Race::creek+i);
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
    std::cout<<"Both mobs, mirrored landings and the independent escape verified.\n";
}
