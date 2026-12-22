#pragma once
#include "tide.hpp"
#include <fstream>
#include <numbers>

namespace hmh::gi::dome {
using Texture=engine::render::Texture;
template<unsigned width,unsigned signature> struct Sheet {
    static constexpr auto rows=width/4;
    static constexpr auto size=width*rows*4;
    using Header=std::array<std::uint32_t,4>;
    static Header header(const tide::Plane& sky) {
        return {signature,width,rows,tide::ibl::checksum(std::as_bytes(std::span(sky)))};
    }
    static void save(const tide::Plane& sky,const std::filesystem::path& path) {
        const auto h=header(sky);
        std::ofstream file(path,std::ios::binary);
        file.write(reinterpret_cast<const char*>(h.data()),sizeof(h));
        file.write(reinterpret_cast<const char*>(sky.data()),std::streamsize(sky.size()));
        file.close();
        if(!file) throw std::runtime_error("Writing atmosphere");
    }
    static Texture load(const std::filesystem::path& path,const char* name) {
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        Header h{};
        if(!file || file.tellg()!=std::streamoff(sizeof(h)+size))
            throw std::runtime_error("Incomplete atmosphere");
        Texture result{name,width,rows,1,engine::render::Format::rgba8,{}};
        result.bytes.resize(size);
        file.seekg(0).read(reinterpret_cast<char*>(h.data()),sizeof(h));
        file.read(reinterpret_cast<char*>(result.bytes.data()),size);
        if(!file || h!=header(result.bytes)) throw std::runtime_error("Damaged atmosphere");
        return result;
    }
    // Matches the sky shader at the start of the shot, before drift.
    static vec3 sample(const Texture& sky,vec3 ray,float gain,vec3 wet) {
        if(ray.y<0) return wet;
        constexpr auto pi=std::numbers::pi_v<float>;
        // Pin the wrap line. Some math libraries return slightly
        // different last bits for the two signed-zero atan2 endpoints.
        const auto u=ray.x==0 ? (ray.z>0 ? 0.f : .5f) :
            .5f+std::atan2(ray.x,-ray.z)/(2*pi);
        const auto v=2*std::asin(std::clamp(ray.y,0.f,1.f))/pi;
        const auto x=u*width-.5f;
        const auto y=std::clamp(v*rows-.5f,0.f,float(rows-1));
        const auto i=int(std::floor(x));
        const auto j=unsigned(y);
        const auto rgb=[&](int a,unsigned b) {
            auto p=sky.bytes.data()+4*(b*width+(unsigned(a+int(width))%width));
            return vec3(p[0],p[1],p[2])*(gain/255);
        };
        auto row=[&](unsigned b){return glm::mix(rgb(i,b),rgb(i+1,b),x-i);};
        return glm::mix(row(j),row(std::min(rows-1,j+1)),y-j);
    }
};
} // namespace hmh::gi::dome
