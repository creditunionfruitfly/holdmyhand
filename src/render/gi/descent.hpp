#pragma once
#include "daybreak.hpp"
#include "flight-config.hpp"
#include "skyfall.hpp"
#include "paris-config.hpp"
#include "day.hpp"
#include "ice.hpp"
#include "daylight.hpp"
#include <engine/render/primitives.hpp>
#include <engine/materials/environment.hpp>
#include <bit>
#include <filesystem>
#include <fstream>
#include <span>

namespace hmh::gi::arc {
namespace r=engine::render;
inline constexpr auto backdrop="Arc of Earth";
inline constexpr auto extent=skyfall::side;
inline constexpr auto levels=std::bit_width(extent);
inline constexpr auto bytes=4*(4*extent*extent-1)/3;
using Header=std::array<std::uint32_t,6>;

inline auto load(const std::filesystem::path& file) {
    std::ifstream input(file,std::ios::binary|std::ios::ate);
    if(!input || input.tellg()!=std::streamoff(sizeof(Header)+3*bytes))
        throw std::runtime_error("Incomplete descent atlas");
    Header h{};
    input.seekg(0).read(reinterpret_cast<char*>(h.data()),sizeof(h));
    if(!input || h[0]!=0x31435241 || h[1]!=extent || h[2]!=bytes)
        throw std::runtime_error("Expected ARC1");
    std::array<r::Texture,3> atlas;
    constexpr const char* names[]={"A planet at dawn","Above the clouds","The river from the air"};
    for(unsigned k=0;k<atlas.size();++k) {
        auto& layer=atlas[k];
        layer={names[k],extent,extent,levels,r::Format::rgba8,{}};
        layer.bytes.resize(bytes);
        input.read(reinterpret_cast<char*>(layer.bytes.data()),bytes);
        if(!input || h[3+k]!=engine::materials::ibl::checksum(std::as_bytes(std::span(layer.bytes))))
            throw std::runtime_error(std::string("Damaged layer ")+names[k]);
    }
    return atlas;
}

// Enclose the entire view including nadir, with its corners still
// inside the original far plane. No world meshes or bindings change
// as the camera moves below the cloud tops.
inline unsigned bind(r::Scene& scene,const std::filesystem::path& file) {
    const auto node=unsigned(scene.nodes.size()),material=unsigned(scene.materials.size());
    const auto vertex=unsigned(scene.vertices.size()),first=unsigned(scene.indices.size());
    const auto base=int(scene.textures.size());
    for(auto& layer:load(file)) scene.textures.push_back(std::move(layer));
    scene.materials.push_back({.name=backdrop,.normalScale=0,.albedo=base,.normal=base+1,
                               .orm=base+2,.doubleSided=true});
    constexpr auto span=quay::farPlane;
    constexpr auto corner=glm::vec3(span/2);
    const auto cube=r::box(span,span,span);
    scene.nodes.push_back({.name=backdrop,.visible=false});
    scene.vertices.insert(scene.vertices.end(),cube.vertices.begin(),cube.vertices.end());
    for(auto index:cube.indices) scene.indices.push_back(vertex+index);
    scene.draws.push_back({node,material,first,unsigned(cube.indices.size()),-corner,corner});
    return node;
}

// The final four chunks belong to the same quay as frame zero.
// Ease the vertical and horizontal speeds to zero at first contact.
inline glm::vec2 approach(double m) {
    const auto height=float(std::clamp((flight::acting::plant-m)/
                            (flight::acting::plant-flight::flare),0.,1.));
    return glm::vec2(landing,runIn)*(height*height);
}

struct Light {
    vec3 direction,radiance;
    float air,space,heat,land;
    explicit Light(double m) {
        const auto ramp=[m](double a,double b){return float(glm::smoothstep(a,b,m));};
        const auto rise=ramp(flight::start,flight::end);
        land=ramp(flight::flare,flight::acting::plant);
        air=rise-land;
        space=ramp(flight::dock,flight::orbit)-ramp(flight::entry,flight::clouds);
        heat=ramp(flight::entry-wake,flight::entry)-ramp(flight::entry,flight::clouds+wakeEnd);
        const auto tint=glm::mix(direct,beam,space)+heat*glm::mix(ember,fire,space);
        const auto light=glm::normalize(glm::mix(sun,key,space));
        const auto ice=frost::key(std::min(m,flight::end));
        direction=glm::normalize(glm::mix(glm::mix(ice,light,rise),sunlight(),land));
        radiance=glm::mix(glm::mix(frost::direct,tint,rise),day::direct,land);
    }
};
} // namespace hmh::gi::arc
