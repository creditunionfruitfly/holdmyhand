#pragma once
#include "dome.hpp"
#include "smoke-config.hpp"

namespace hmh::gi::smoke {
using dome::Texture;
using Map=dome::Sheet<width,0x314b4d53>; // SMK1
inline constexpr auto rows=Map::rows,size=Map::size;
inline auto header(const tide::Plane& v) { return Map::header(v); }
inline void save(const tide::Plane& v,const std::filesystem::path& p) { Map::save(v,p); }
inline Texture load(const std::filesystem::path& p) { return Map::load(p,"Light through smoke"); }
// The square-root transfer allocates more than one code per linear
// step in the shaded smoke. Match the filtered lookup on the device.
inline vec3 sample(const Texture& sky,vec3 ray) {
    if(ray.y<0) return wet;
    const auto c=Map::sample(sky,ray,1,wet);
    return c*c*gain;
}

inline void bind(engine::render::Scene& scene,Texture sky) {
    const auto it=std::ranges::find(scene.materials,"Heavens",&engine::render::Material::name);
    if(it==scene.materials.end() || it->normal>=0 || sky.bytes.size()!=size)
        throw std::runtime_error("Missing sky slot");
    it->normal=int(scene.textures.size());
    it->normalScale=0;
    scene.textures.push_back(std::move(sky));
}
} // namespace hmh::gi::smoke
