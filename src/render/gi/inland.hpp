#pragma once
#include "coastal.hpp"
#include "ember.hpp"
#include "australia-config.hpp"

namespace hmh::gi::ember {
inline float phase(double metres) {
    return float(glm::smoothstep(australia::start,australia::end,metres));
}
inline vec3 key(double metres) {
    if(metres<=australia::start) return tide::key(metres);
    return glm::normalize(glm::mix(glm::normalize(tide::sun),glm::normalize(sun),phase(metres)));
}

inline auto address(unsigned k,unsigned x,unsigned y,unsigned z) {
    const auto& strip=bands[k*ny+y];
    const auto second=z>=half;
    return flood::address(strip.x+z-(second ? half-1 : 0),strip.y+x+(second ? nx : 0));
}

inline bool receiver(std::string_view name) {
    return name.starts_with("Ember ") && name!="Ember Coat" && name!="Ember Wick" && name!="Ember Beacon";
}
inline unsigned bind(engine::render::Scene& scene,Plane plane) {
    if(plane.size()!=4*area) throw std::runtime_error("Missing stock route sun map");
    const auto id=unsigned(scene.textures.size());
    bool gravel=false;
    for(auto& m:scene.materials) {
        if(!receiver(m.name)) continue;
        if(m.orm>=0) {
            const auto& map=scene.textures.at(m.orm);
            const auto it=std::ranges::find_if(tiles,[&](auto t){return map.name==t.name;});
            if(m.normal<0 || m.albedo<0 || it==std::end(tiles))
                throw std::runtime_error("Incomplete bush finish "+m.name);
            m.roughness=it->rough;
            m.metallic=it->metal;
        }
        gravel|=m.name=="Ember Clay";
        m.orm=int(id);
    }
    if(!gravel) throw std::runtime_error("Missing road");
    scene.textures.push_back({"Ember sunlight",across,along,1,engine::render::Format::rgba8,std::move(plane)});
    return id;
}

// Both maps are resident throughout the overlap. Blend visibility at
// each height before packing the three bytes in the instance word.
inline float shade(const Plane& coast,const Plane& bush,vec3 at,double metres) {
    if(metres<=australia::start) return tide::shade(coast,at,metres);
    at.z-=float(metres);
    unsigned word=0;
    const auto t=phase(metres);
    for(unsigned i=0;i<3;i++) {
        at.y=std::max(start.y,capture.y*(i*.5f));
        const auto covered=tide::occlusion<samples,across,along>(bush,at,sun,sx,left,back,height);
        const auto level=t<1 ? glm::mix(tide::blocked(coast,at),covered,t) : covered;
        word|=unsigned(255*level+.5f)<<(8*i);
    }
    return float(word);
}
} // namespace hmh::gi::ember
