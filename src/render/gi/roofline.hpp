#pragma once
#include "boulevard.hpp"
#include "descent.hpp"
#include <glm/gtc/matrix_transform.hpp>

namespace hmh::gi::arc::town {
inline constexpr auto district="The river bends";
inline constexpr auto landmark="At the turn";
constexpr float reduction=quay::farPlane/skyfall::side;

// Render a small fixed orthographic shadow once on creation. The red
// channel is the height of the highest caster, green the vertical height
// above the nearest street. No per-frame atlas uploads.
struct Shade {
    r::Texture texture{"The quays at dawn",relief,relief,1,r::Format::rgba8,{}};
    Shade() {texture.bytes.resize(std::size_t(relief)*relief*4);}
    void triangle(vec3 a,vec3 b,vec3 c,unsigned channel) {
        const auto project=[=](vec3 p) {
            if(!channel) p-=sun*(p.y/sun.y);
            return vec2(p.x,p.z)+vec2(relief/2.f,relief*3.f/4)-vec2(.5f);
        };
        const auto u=project(a),v=project(b),w=project(c);
        const auto box=glm::ivec2(glm::max(vec2(0),glm::ceil(glm::min(u,glm::min(v,w)))));
        const auto end=glm::ivec2(glm::min(vec2(relief-1),glm::floor(glm::max(u,glm::max(v,w)))));
        if(end.x<box.x || end.y<box.y) return;
        const glm::mat2 frame(v-u,w-u);
        if(glm::determinant(frame)==0) return;
        const auto inverse=glm::inverse(frame);
        for(int y=box.y;y<=end.y;++y) for(int x=box.x;x<=end.x;++x) {
            auto t=inverse*(vec2(x,y)-u);
            if(t.x<0 || t.y<0 || t.x+t.y>1) continue;
            const float h=a.y+(b.y-a.y)*t.x+(c.y-a.y)*t.y;
            auto& target=texture.bytes[4*(unsigned(y)*relief+unsigned(x))+channel];
            target=std::max(target,std::uint8_t(std::clamp(h*255/(2*cornice),0.f,255.f)));
        }
    }
    void build(const Scene& s,const r::Draw& draw) {
        for(unsigned i=draw.firstIndex;i<draw.firstIndex+draw.indexCount;i+=3) {
            const auto vertex=[&](unsigned j){return s.vertices[s.indices[i+j]].position;};
            for(unsigned channel:{0u,1u}) triangle(vertex(0),vertex(1),vertex(2),channel);
        }
    }
};

inline unsigned build(Scene& scene) {
    const auto node=unsigned(scene.nodes.size()),first=unsigned(scene.indices.size());
    const auto draw=std::ranges::find_if(scene.draws,[&](const r::Draw& d) {
        return scene.nodes[d.node].name=="La dame de fer";
    });
    if(draw==scene.draws.end()) throw std::runtime_error("Missing Paris landmark");
    auto tower=*draw;
    const auto original=tower.node;
    const auto mat=unsigned(scene.materials.size());
    auto coating=scene.materials[scene.draws.back().material];
    if(coating.name!=backdrop) throw std::logic_error("Build after the Earth");
    Builder city{scene};
    city.build();
    scene.nodes.push_back({.name=district,.visible=false});
    scene.draws.push_back({node,mat,first,unsigned(scene.indices.size())-first,city.low,city.high});
    Shade shade;
    shade.build(scene,scene.draws.back());
    coating.name=district;
    coating.albedo=int(scene.textures.size());
    scene.materials.push_back(coating);
    scene.textures.push_back(std::move(shade.texture));
    // The silhouette comes from the actual Paris pack. A second
    // transform shares the complete lattice and all its indices.
    tower.node=node+1;
    tower.material=mat+1;
    scene.nodes.push_back({.name=landmark,.visible=false});
    scene.draws.push_back(tower);
    coating.name=landmark;
    scene.materials.push_back(coating);
    return original;
}

inline void setView(Scene& scene,unsigned node,unsigned original,double metres,vec3 eye) {
    auto& streets=scene.nodes[node];
    auto& tower=scene.nodes[node+1];
    streets.visible=tower.visible=metres>flight::flare-cloudOut && metres<flight::acting::plant;
    if(!streets.visible) return;
    const float m=float(metres);
    const auto drop=(m-float(flight::clouds))/(flight::acting::plant-float(flight::clouds));
    auto local=glm::translate(glm::mat4(1),eye);
    local=glm::rotate(local,glm::radians(glm::mix(incline,approachTilt,drop)),vec3(1,0,0));
    local=glm::scale(local,vec3(reduction));
    streets.local=glm::translate(local,-lift(skyfall::side*glm::mix(wide,closeView,drop)));
    const auto& street=scene.nodes[original].local;
    const auto site=glm::scale(glm::translate(streets.local,spire()),vec3(scale));
    const auto from=site*glm::mat4(glm::mat3(street));
    const auto match=glm::translate(glm::scale(glm::translate(glm::mat4(1),eye),
                                              vec3(reduction*scale)),-eye)*street;
    // Both sides of the angular dissolve see the same original tower
    // once its tip emerges through the last bank of vapour.
    const float t=glm::smoothstep(float(flight::flare)+delivery/4,float(flight::flare)+delivery,m);
    tower.local=from*(1-t)+match*t;
}
} // namespace hmh::gi::arc::town
