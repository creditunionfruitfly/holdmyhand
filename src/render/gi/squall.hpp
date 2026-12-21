#pragma once
#include "dome.hpp"
#include "squall-config.hpp"

namespace hmh::gi::squall {
using dome::Texture;
using Map=dome::Sheet<width,0x314c5153>; // SQL1
inline constexpr auto rows=Map::rows,size=Map::size;
inline auto header(const tide::Plane& v) { return Map::header(v); }
inline void save(const tide::Plane& v,const std::filesystem::path& p) { Map::save(v,p); }
inline Texture load(const std::filesystem::path& p) { return Map::load(p,"Over the reef"); }
inline vec3 sample(const Texture& sky,vec3 ray) { return Map::sample(sky,ray,gain,wet); }

inline void bind(engine::render::Scene& scene,Texture sky) {
    unsigned found=0;
    for(auto& m:scene.materials) if(m.name=="Heavens" || m.name=="Tide Sea") {
        found|=m.name=="Heavens" ? 1u : 2u;
        m.orm=int(scene.textures.size());
    }
    if(found!=3) throw std::runtime_error("Missing sea or sky");
    scene.textures.push_back(std::move(sky));
}
} // namespace hmh::gi::squall
