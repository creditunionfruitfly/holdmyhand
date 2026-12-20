#pragma once
#include "erg.hpp"
#include "neon.hpp"
#include "tokyo-config.hpp"

namespace hmh::gi::neon {
inline float phase(double metres) {
    return float(glm::smoothstep(tokyo::start,tokyo::end,metres));
}

inline vec3 key(double metres) {
    const auto amount=phase(metres);
    if(amount<=0) return erg::key(metres);
    return glm::normalize(glm::mix(erg::key(metres),glm::normalize(sun),amount));
}

inline void bind(engine::render::Scene& scene,engine::render::Texture reflection) {
    int slot=-1;
    bool street=false,painted=false;
    for(const auto& m:scene.materials) {
        if(m.name!="Rain Rain" && m.name!="Rain Paint") continue;
        if(m.orm<0 || m.albedo<0 || m.normal<0 || scene.textures.at(m.orm).name!="Rain-arm" ||
           (slot>=0 && slot!=m.orm)) throw std::runtime_error("Missing street maps");
        slot=m.orm;
        street|=m.name=="Rain Rain";
        painted|=m.name=="Rain Paint";
    }
    if(!street || !painted) throw std::runtime_error("Missing road or crossing paint");
    scene.textures.at(slot)=std::move(reflection);
}
} // namespace hmh::gi::neon
