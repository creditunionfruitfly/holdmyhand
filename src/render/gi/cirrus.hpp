#pragma once
#include "dome.hpp"
#include "cirrus-config.hpp"
#include "smoke-config.hpp"

namespace hmh::gi::cirrus {
using dome::Texture;
using Map=dome::Sheet<width,0x31554c42>; // BLU1
inline constexpr auto rows=Map::rows,size=Map::size;
inline void save(const tide::Plane& v,const std::filesystem::path& p) { Map::save(v,p); }
inline Texture load(const std::filesystem::path& p) { return Map::load(p,"Morning over ice"); }
inline vec3 sample(const Texture& sky,vec3 ray) {
    if(ray.y<0) return wet;
    const auto c=Map::sample(sky,ray,1,wet);
    return c*c*gain;
}

// One texture array binding. Three sheets wrap in longitude. Sample
// inside half a texel of their upper and lower edges at the equator.
inline void bind(engine::render::Scene& scene,const Texture& sky) {
    static_assert(smoke::width==width);
    const auto it=std::ranges::find(scene.materials,"Heavens",&engine::render::Material::name);
    if(it==scene.materials.end() || it->normal<0 || sky.bytes.size()!=size)
        throw std::runtime_error("Missing Antarctic dome");
    auto& sheet=scene.textures.at(it->normal);
    if(sheet.width!=width || sheet.height!=2*rows || sheet.bytes.size()!=2*size ||
       sheet.format!=engine::render::Format::rgba8)
        throw std::runtime_error("Missing White Night dome");
    sheet.height+=rows;
    sheet.bytes.insert(sheet.bytes.end(),sky.bytes.begin(),sky.bytes.end());
}
} // namespace hmh::gi::cirrus
