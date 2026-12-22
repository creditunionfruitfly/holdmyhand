#include "render/palette.hpp"
#include "render/gi/roofline.hpp"
#include "render/vertex_pool.hpp"
#include "density.hpp"
#include <algorithm>
#include <cstring>
#include <iostream>
#include <source_location>
#include <span>
#include <set>
#include <string>

namespace {
using namespace hmh;
using namespace engine::render;
void check(bool ok,std::source_location at=std::source_location::current()) {
    if (!ok) throw std::runtime_error("Vertex pool at "+std::to_string(at.line()));
}
void lighting(Review& review) {
    const auto& scene=review.stage.scene;
    const auto n=scene.draws.size();
    paint::Palette full,lighter;
    full.prepare(review,false);
    lighter.prepare(review,true);
    check(full.air.size()==n && full.ground.size()==n);
    check(lighter.air.size()==n && lighter.ground.size()==n);
    const paint::Style ground{{},review,full.ground,0};
    const paint::Style air{{},review,full.air,float(flight::orbit)};
    bool face=false,hand=false,staticPart=false,movingCaster=false;
    for(unsigned i=0;i<n;++i) {
        const auto& draw=scene.draws[i];
        const auto& mat=scene.materials[draw.material];
        const auto& sky=review.passage.air();
        check(lighter.ground[i].shader==full.ground[i].shader+1);
        check(lighter.air[i].shader==full.air[i].shader+1);
        DrawStyle dry{},high{};
        ground.configure(i,mat,dry);
        air.configure(i,mat,high);
        check(dry.detail.y==0 && high.detail.y==float(flight::orbit));
        if (sky.contains(draw.node)) {
            check(high.castsShadow==sky.moving(draw.node));
            if (high.castsShadow) movingCaster=true;
            else staticPart=true;
        }
        const auto& brush=full.air[i];
        if(brush.light==paint::Brush::Light::face || brush.light==paint::Brush::Light::grip) {
            const bool grip=brush.light==paint::Brush::Light::grip;
            check(dry.detail.z==0);
            review.faceShade=grip ? 0 : 1;
            review.gripShade=grip ? 1 : 0;
            air.configure(i,mat,high);
            check(high.detail.z==1);
            review.faceShade=review.gripShade=0;
            air.configure(i,mat,high);
            check(high.detail.z==0);
            face|=!grip;
            hand|=grip;
        }
    }
    check(face && hand && staticPart && movingCaster);
}
void arrival(Review& review) {
    namespace t=gi::arc::town;
    auto& s=review.stage.scene;
    const auto node=review.planet+1;
    const auto& ground=s.nodes.at(node);
    const auto& tower=s.nodes.at(node+1);
    check(!tower.visible && !ground.visible);
    const auto draw=[&](unsigned id)->const Draw& {
        auto part=std::ranges::find(s.draws,id,&Draw::node);
        check(part!=s.draws.end());
        return *part;
    };
    const auto& shared=draw(review.landmark);
    const auto& image=draw(node+1);
    check(shared.firstIndex==image.firstIndex && shared.indexCount==image.indexCount);
    const auto& atlas=s.textures.at(s.materials.at(draw(node).material).albedo);
    check(atlas.width==t::relief && atlas.height==t::relief);
    check(std::ranges::max(atlas.bytes)>0);
    const glm::vec3 eye(0,config::link,0);
    const auto contact=double(flight::acting::plant);
    const auto reset=flight::flare-t::cloudOut;
    for(auto m:{reset,flight::flare,flight::flare+t::delivery,contact,0.}) {
        t::setView(s,node,review.landmark,m,eye);
        check(tower.visible==ground.visible && tower.visible==(m>reset && m<contact));
        if(!ground.visible) continue;
        const auto drop=float((m-flight::clouds)/(contact-flight::clouds));
        const auto altitude=glm::mix(t::wide,t::closeView,drop)*skyfall::side;
        const auto tilt=glm::radians(glm::mix(t::incline,t::approachTilt,drop));
        for(const auto p:{draw(node).minimum,draw(node).maximum,t::spire()}) {
            const glm::vec3 relative=glm::vec3(ground.local*glm::vec4(p,1))-eye;
            check(glm::length(relative)<quay::farPlane);
            const auto dir=glm::vec3(relative.x,relative.y*std::cos(tilt)+relative.z*std::sin(tilt),
                                   relative.z*std::cos(tilt)-relative.y*std::sin(tilt));
            check(glm::distance(dir/t::reduction+t::lift(altitude),p)<1.f/skyfall::side);
        }
        if(m>=flight::flare+t::delivery) for(const auto p:{image.minimum,image.maximum}) {
            const auto ray=[&](glm::mat4 matrix){return glm::normalize(glm::vec3(matrix*glm::vec4(p,1))-eye);};
            check(glm::distance(ray(tower.local),ray(s.nodes[review.landmark].local))<1.f/skyfall::side);
        }
    }
}
void seams() {
    Scene s;
    shareStageVertices(s);
    const Vertex v{{1,0,0},{0,1,0},{1,1},{1,0,0,1},{1,1,1,1}};
    s.vertices.assign(8,v);
    s.vertices[1].position.x=0;
    s.vertices[2].uv.x=0;
    s.vertices[3].normal.y=-1;
    s.vertices[4].tangent.w=-1;
    s.vertices[5].color.w=0;
    s.vertices[6].position.z=-0.f;
    s.indices={0,1,2,3,4,5,6,7,1};
    // More variants than fields. Exercise repeated inputs and repeated
    // indices while keeping the sign bit and the baked alpha distinct.
    const auto original=s.vertices;
    const auto indices=s.indices;
    shareStageVertices(s);
    check(s.vertices.size()==original.size()-1 && s.indices.size()==indices.size());
    for (std::size_t i=0;i<indices.size();++i)
        check(std::memcmp(&s.vertices.at(s.indices[i]),&original[indices[i]],sizeof(Vertex))==0);
    check(s.indices[0]==s.indices[7]);
    s.deform.firstVertex=unsigned(s.vertices.size());
    bool refused=false;
    try { shareStageVertices(s); } catch (const std::logic_error&) { refused=true; }
    check(refused);
}
}

int main(int argc,char** argv) {
    check(argc==2);
    seams();
    const auto stride=std::ranges::min(density::modes,{},&density::Mode::stride).stride;
    Track track(false);
    static std::set<std::string> consumed;
    Review view(track,argv[1],true,true,stride,false,false,false,false,false,false,false,true,
                [](const char* name){check(consumed.insert(name).second);});
    // No original asset is ever removed from the native filesystem.
    const auto stages=std::filesystem::path(argv[1]).parent_path()/"stages";
    for (const auto& name : consumed) check(std::filesystem::exists(stages/name));
    for (const auto& name : {"paris.pack","temple-light.pack","sahara.pack","scramble-light.pack",
                            "miami-sky.pack","australia.pack","neva-light.pack","polar.pack","flight-sky.pack"})
        check(consumed.contains(name));
    auto& s=track.scene;
    check(view.finale && view.ice && s.deform.firstVertex<s.vertices.size());
    lighting(view);
    arrival(view);
    const auto bytes=std::span(s.vertices).size_bytes();
    std::cout<<s.vertices.size()<<" vertices, "<<bytes<<" bytes of "<<density::vertexBufferBytes<<'\n';
    check(bytes<=density::vertexBufferBytes);
    check(std::span(s.indices).size_bytes()<=density::vertexBufferBytes);
    for (std::size_t i=0;i<s.draws.size();++i) {
        const auto& draw=s.draws[i];
        check(draw.firstIndex<=s.indices.size() && draw.indexCount<=s.indices.size()-draw.firstIndex);
        for (auto index:std::span(s.indices).subspan(draw.firstIndex,draw.indexCount)) {
            check(index<s.vertices.size());
            check((index<s.deform.firstVertex)==(i<s.deform.firstDraw));
        }
    }
}
