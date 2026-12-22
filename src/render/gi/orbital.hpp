#pragma once
#include "afterglow.hpp"
#include <engine/materials/environment.hpp>
#include <engine/render/scene.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <span>
#include <vector>

namespace hmh::gi::orbital {
using glm::vec3;
using Field=std::vector<std::uint8_t>;
using Header=std::array<std::uint32_t,7>;
constexpr auto laneBytes=columns*rows*levels;
constexpr auto pitch=span/columns;
struct Light {
    Field surface, grip;
    Header header() const {
        const auto crc=[](const Field& a) {
            return engine::materials::ibl::checksum(std::as_bytes(std::span(a)));
        };
        return {0x3152524f,columns,rows,levels,unsigned(surface.size()/4),crc(surface),crc(grip)}; // ORR1
    }
};

inline Light read(const std::filesystem::path& path,std::size_t count) {
    std::ifstream in(path,std::ios::binary|std::ios::ate);
    if(!in || in.tellg()!=std::streamoff(sizeof(Header)+count*4+laneBytes))
        throw std::runtime_error("Invalid flight light length");
    Header h{};
    Light result{Field(count*4),Field(laneBytes)};
    in.seekg(0).read(reinterpret_cast<char*>(h.data()),sizeof(h));
    for(auto* field:{&result.surface,&result.grip})
        in.read(reinterpret_cast<char*>(field->data()),std::streamsize(field->size()));
    if(!in || result.header()!=h) throw std::runtime_error("Station illumination mismatch");
    return result;
}

inline Field bind(std::span<engine::render::Vertex> vertices,Light data) {
    if(vertices.size()*4!=data.surface.size() || data.grip.size()!=laneBytes)
        throw std::invalid_argument("Stale orbital return");
    for(std::size_t i=0;i<vertices.size();++i) {
        auto& v=vertices[i];
        const auto* p=data.surface.data()+i*4;
        const auto q=vec3(p[0],p[1],p[2])/255.f;
        const auto rgb=gain*q*q;
        const auto value=std::max({rgb.x,rgb.y,rgb.z});
        const auto tint=value>0 ? glm::mix(vec3(1),rgb/value,hue) : vec3(1);
        v.color=glm::vec4(vec3(v.color)*tint,p[3]/255.f);
        v.tangent.w=std::copysign(1+value,v.tangent.w);
    }
    return std::move(data.grip);
}

// Interpolate in the local corridor first. The fragment program interpolates
// vertically between the three samples carried in the existing brush field.
inline float shade(std::span<const std::uint8_t> grip,vec3 p,double m) {
    if(m<from || m>=from+rows*pitch || grip.empty()) return 0;
    const auto col=std::clamp((p.x+span/2)/pitch-.5f,0.f,float(columns-1));
    const auto row=std::clamp((float(m)-p.z-from)/pitch-.5f,0.f,float(rows-1));
    const auto i=std::min(columns-2,unsigned(col)),j=std::min(rows-2,unsigned(row));
    unsigned mask=0;
    for(unsigned k=0;k<levels;++k) {
        const auto sample=[&](unsigned r) {
            const auto pixel=(r*columns+i)*levels+k;
            return glm::mix(float(grip[pixel]),float(grip[pixel+levels]),col-i);
        };
        const auto q=glm::mix(sample(j),sample(j+1),row-j);
        mask|=unsigned(q+.5f)<<(k*8);
    }
    return float(mask);
}
} // namespace hmh::gi::orbital
