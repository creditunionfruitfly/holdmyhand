#pragma once
#include "inland.hpp"
#include "night.hpp"
#include "pearl.hpp"
#include "lamps.hpp"
#include "world/river.hpp"

namespace hmh::gi::night {
inline float phase(double metres) {
    return float(glm::smoothstep(neva::start,neva::end,metres));
}
inline vec3 key(double metres) {
    if(metres<=neva::start) return ember::key(metres);
    // The set turns beneath a steady sky. Rotate the light and both
    // actors' shadows by exactly the same angle as the bridge.
    const auto local=glm::mat3(world::PierFrame(metres).view())*sun;
    return glm::normalize(glm::mix(glm::normalize(ember::sun),glm::normalize(local),phase(metres)));
}
inline bool receiver(std::string_view name) {
    return name.starts_with("Neva ") && name!="Neva River" && name!="Neva Core" &&
           name!="Neva Tail" && name!="Neva Foam" && name!="Neva Wake" &&
           name!="Neva Beacon" && name!="Neva Lamp" && name!="Neva Pearl" && name!="Neva Pane";
}
inline unsigned bind(engine::render::Scene& scene,Layers v) {
    using engine::render::Format;
    if(v.access.size()!=accessBytes || v.mirror.size()!=imageBytes)
        throw std::runtime_error("Incomplete river layers");
    const auto sky=std::ranges::find(scene.materials,"Heavens",&engine::render::Material::name);
    if(sky==scene.materials.end() || sky->normal<0 || scene.textures.at(sky->normal).height!=2*pearl::rows)
        throw std::runtime_error("Incomplete June sheet");
    illuminate(scene);
    auto id=unsigned(scene.textures.size());
    bool seen=false,flags=false,oak=false;
    for(auto& m:scene.materials) {
        if(m.name=="Neva River") {
            m.albedo=int(id+1);
            m.normal=sky->normal;
            m.normalScale=0;
            seen=true;
        }
        if(!receiver(m.name)) continue;
        if(m.orm>=0) {
            const auto& map=scene.textures.at(m.orm);
            const auto it=std::ranges::find_if(tiles,[&](auto t){return map.name==t.name;});
            if(m.normal<0 || m.albedo<0 || it==std::end(tiles))
                throw std::runtime_error("Incomplete river surface "+m.name);
            m.roughness=it->rough;
            m.metallic=it->metal;
        }
        flags|=m.name=="Neva Flags";
        oak|=m.name=="Neva Oak";
        m.orm=int(id);
    }
    if(!seen || !flags || !oak) throw std::runtime_error("Missing landing");
    scene.textures.push_back({"Neva shadows",across,along,1,Format::rgba8,std::move(v.access)});
    scene.textures.push_back({"Neva reflections",columns,lines*views,1,Format::rgba8,std::move(v.mirror)});
    return id;
}

// Interpolate linear access in distance and height before quantising.
// The grip always has its own lookup, even on the inside of the turn.
inline float shade(float before,const Plane& p,vec3 local,double metres) {
    if(metres<=neva::start) return before;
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
} // namespace hmh::gi::night
