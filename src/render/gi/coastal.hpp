#pragma once
#include "blue.hpp"
#include "tide.hpp"
#include "miami-config.hpp"
#include <string_view>

namespace hmh::gi::tide {
inline float phase(double metres) {
    return float(glm::smoothstep(miami::start,miami::end,metres));
}
inline vec3 key(double metres) {
    return glm::normalize(glm::mix(neon::key(metres),glm::normalize(sun),phase(metres)));
}

// The normal and colour maps keep their own tiled UVs. The linear
// slot addresses one shared light map in world coordinates.
inline bool receiver(std::string_view name) {
    return name=="Tide Pavers" || name=="Tide Lime" || name=="Tide Sand" ||
           name=="Tide Timber" || name=="Tide Glass" || name=="Tide Metal" ||
           name=="Tide Enamel" || name=="Tide Inlay";
}
inline unsigned bind(engine::render::Scene& scene,Layers layers) {
    auto& plane=layers.solar;
    if(layers.reflections.size()!=bytesPerMirrorSheet) throw std::runtime_error("Incomplete mirror");
    using engine::render::Format;
    if(plane.size()!=4*area) throw std::runtime_error("Incomplete solar atlas");
    const auto id=unsigned(scene.textures.size());
    bool seen=false,sea=false;
    for(auto& mat:scene.materials) {
        if(mat.name=="Tide Sea") {
            mat.albedo=int(id+1);
            sea=true;
        }
        if(!receiver(mat.name)) continue;
        if(mat.orm>=0) {
            const auto& map=scene.textures.at(mat.orm);
            const auto it=std::ranges::find_if(tiles,[&](auto t){return map.name==t.name;});
            if(mat.normal<0 || mat.albedo<0 || it==std::end(tiles))
                throw std::runtime_error("Incomplete beach surface "+mat.name);
            mat.roughness=it->rough;
            mat.metallic=it->metal;
        }
        seen|=mat.name=="Tide Pavers";
        mat.orm=int(id);
    }
    if(!seen || !sea) throw std::runtime_error("Missing promenade");
    scene.textures.push_back({"Tide sunlight",across,along,1,Format::rgba8,std::move(plane)});
    scene.textures.push_back({"Under the bow",mirrorWidth,mirrorHeight,1,Format::rgba8,
                              std::move(layers.reflections)});
    return id;
}

// The close actors need their own material slots. Transfer area
// visibility along the height of each actor in a single 24-bit integer.
// A tent integrates the sparse leaves over a moving patch the width of
// the sample kernel. Height bins crossfade continuously in the shader.
template<unsigned taps,unsigned width,unsigned depth>
inline float occlusion(const Plane& plane,vec3 p,vec3 sun,float sx,float left,float back,float height) {
    const auto pitch=sx/width;
    const auto base=p-p.y*(sun/sun.y);
    const auto x=(base.x-left)/pitch-.5f;
    const auto y=(-base.z-back)/pitch-.5f;
    constexpr int radius=int(taps)/2;
    if(x<radius || y<radius || x>=width-radius || y>=depth-radius) return 0;
    float sum=0;
    for(int j=int(y)+1-radius;j<=int(y)+radius;j++) {
        const auto row=4*unsigned(j)*width;
        const auto wy=radius-std::abs(float(j)-y);
        for(int i=int(x)+1-radius;i<=int(x)+radius;i++) {
            const auto at=row+4*unsigned(i);
            const auto word=unsigned(plane[at+2])*256+plane[at+3];
            const auto top=float(word)*(height/65535);
            const auto wx=radius-std::abs(float(i)-x);
            sum+=wx*wy*glm::smoothstep(p.y,p.y+pitch,top);
        }
    }
    return std::clamp(sum/(radius*radius*radius*radius),0.f,1.f);
}
inline float blocked(const Plane& plane,vec3 p) {
    return occlusion<samples,across,along>(plane,p,sun,sx,left,back,height);
}
inline float shade(const Plane& plane,vec3 at,double metres) {
    if(metres<miami::start) return 0;
    at.z-=float(metres);
    unsigned word=0;
    for(unsigned i=0;i<3;i++) {
        at.y=std::max(start.y,capture.y*(i*.5f));
        word|=unsigned(blocked(plane,at)*255+.5f)<<(8*i);
    }
    return float(word);
}
} // namespace hmh::gi::tide
