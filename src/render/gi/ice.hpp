#pragma once
#include "cirrus.hpp"
#include "frost.hpp"
#include "white.hpp"
#include "world/shelf.hpp"

namespace hmh::gi::frost {
inline float phase(double m) { return float(glm::smoothstep(polar::start,polar::end,m)); }
inline vec3 key(double m) {
    if(m<=polar::start) return night::key(m);
    const auto local=glm::mat3(world::ShelfFrame(m).view())*sun;
    return glm::normalize(glm::mix(night::key(polar::start),glm::normalize(local),phase(m)));
}
inline vec3 ambient(const Environment& light,unsigned x,unsigned y,unsigned z) {
    vec3 l0;
    for(unsigned k=0;k<3;k++) {
        const auto index=pair((k/2)*station+y*nx+x,z,k);
        l0[k]=glm::unpackHalf1x16(light.rgba16f.at(index));
    }
    return l0;
}

// The scalar in the magnitude of tangent.w is independent of its sign.
// Keep the chromaticity in the linear tint and the disc coverage in A.
// An untouched 1 in A selects the free-moving probe-lit path.
inline void daylight(std::span<engine::render::Vertex> vertices,const Plane& data) {
    if(data.size()!=vertices.size()*4) throw std::runtime_error("Ice lighting surface count");
    for(std::size_t i=0;i<vertices.size();++i) {
        const auto* p=data.data()+4*i;
        if(p[3]==255) continue;
        auto& v=vertices[i];
        const auto q=vec3(p[0],p[1],p[2])/255.f;
        const auto rgb=gain*q*q;
        const auto value=std::max({rgb.x,rgb.y,rgb.z});
        const auto tint=value>0 ? rgb/value : vec3(1);
        v.color=glm::vec4(vec3(v.color)*tint,p[3]/255.f);
        v.tangent.w=std::copysign(1+value,v.tangent.w);
    }
}

inline unsigned bind(engine::render::Scene& scene,std::span<engine::render::Vertex> vertices,Layers layers) {
    using engine::render::Format;
    const auto dome=std::ranges::find(scene.materials,"Heavens",&engine::render::Material::name);
    if(dome==scene.materials.end() || dome->normal<0 ||
       scene.textures.at(dome->normal).height!=3*cirrus::rows ||
       layers.access.size()!=accessBytes || layers.mirror.size()!=imageBytes)
        throw std::runtime_error("Incomplete Antarctic light");
    const auto id=unsigned(scene.textures.size());
    bool floor=false,cave=false,sea=false;
    for(auto& m:scene.materials) {
        if(!m.name.starts_with("Polar ")) continue;
        if(m.name=="Polar Fjord") {
            m.albedo=int(id+1);
            m.normal=dome->normal;
            m.normalScale=0;
            sea=true;
            continue;
        }
        if(m.orm>=0) {
            const auto& map=scene.textures.at(m.orm);
            const auto it=std::ranges::find_if(tiles,[&](auto t){return t.name==map.name;});
            if(m.normal<0 || m.albedo<0 || it==std::end(tiles))
                throw std::runtime_error("Incomplete glacial material "+m.name);
            m.roughness=it->rough;
            m.metallic=it->metal;
        }
        floor|=m.name=="Polar Firn";
        cave|=m.name=="Polar Blue";
        m.orm=int(id);
    }
    if(!floor || !cave || !sea) throw std::runtime_error("Missing ice surface");
    daylight(vertices,layers.surface);
    scene.textures.push_back({"Ice access",across,along+lining,1,Format::rgba8,std::move(layers.access)});
    scene.textures.push_back({"Inlet",columns,lines*views,1,Format::rgba8,std::move(layers.mirror)});
    return id;
}

// Interpolate linear access in distance and height before quantising.
// The grip always has its own lookup, even on the inside of the turn.
inline float shade(float before,const Plane& p,vec3 local,double metres) {
    if(metres<=polar::start) return before;
    const float pitch=span/across;
    auto x=std::clamp((local.x+span/2)/pitch-.5f,0.f,float(across-1));
    auto y=std::clamp((float(metres)-local.z-from)/pitch-.5f,0.f,float(along-1));
    const auto i=std::min(unsigned(x),across-2),j=std::min(unsigned(y),along-2);
    const auto t=phase(metres);
    unsigned next=0;
    for(unsigned k=0;k<3;++k) {
        const auto sample=[&](unsigned row) {
            const auto at=4*(row*across+i)+(k?k+1:0);
            return glm::mix(float(p[at]),float(p[at+4]),x-i);
        };
        const float a=float((unsigned(before)>>(k*8))&255u);
        const auto b=255-glm::mix(sample(j),sample(j+1),y-j);
        next|=unsigned(glm::mix(a,b,t)+.5f)<<(8*k);
    }
    return float(next);
}
} // namespace hmh::gi::frost
