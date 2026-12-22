#pragma once
#include "frost-config.hpp"
#include "tide.hpp"
#include <glm/gtc/packing.hpp>

namespace hmh::gi::frost {
using grid::Environment;
using tide::Plane;
using Words=std::vector<std::uint16_t>;
constexpr unsigned station=nx*ny,band=nz*station;
constexpr unsigned lanes=3*flood::bands+1,levels=std::size(flood::levels);
constexpr unsigned words=lanes*band+2*levels*face*face*3;
constexpr unsigned accessBytes=4*across*(along+lining),imageBytes=4*columns*lines*views;
constexpr unsigned width=2*grid::integralSide;
static_assert(flood::bands==9 && levels==4 && nz==grid::integralSide);
static_assert(lanes/2*station+2*face<=width && levels*3/2*face<=nz);

// The bottom half of archColumn stores identical coverage in R, G, B.
// Paris archIntegral reads only R. Pairs of horizontally filtered strips
// in GB carry RGB L2 and sky visibility. Twelve squares at the edge
// carry the outdoor and chamber octahedra interleaved by component.
constexpr unsigned at(unsigned lane,unsigned z,unsigned x,unsigned y) {
    return lane*band+(x+nx*y)*nz+z;
}
constexpr unsigned reflection(unsigned room,unsigned k,unsigned x,unsigned y) {
    return lanes*band+3*(x+face*(y+face*(k+levels*room)));
}
inline auto pair(unsigned x,unsigned y,unsigned component) {
    return flood::ibl::channel(grid::atlasSize,8,1+width+x,1+3*nz+y)+1+component%2;
}
template<class F> void visit(F fn) {
    for(unsigned i=0;i<lanes;i++) for(unsigned y=0;y<ny;++y)
        for(unsigned x=0;x<nx;x++) for(unsigned z=0;z<nz;++z)
            fn(at(i,z,x,y),pair((i/2)*station+y*nx+x,z,i));
    for(unsigned k=0;k<levels;++k) for(unsigned y=0;y<face;++y) for(unsigned x=0;x<face;++x)
        for(unsigned i=0;i<6;++i) {
            const unsigned square=k*3+i/2;
            fn(reflection(i/3,k,x,y)+i%3,pair(lanes/2*station+(square%2)*face+x,square/2*face+y,i));
        }
}
inline void install(Environment& light,const Words& block) {
    if(light.width!=grid::atlasSize*4 || light.height!=grid::atlasSize*3 || block.size()!=words)
        throw std::invalid_argument("Blue Passage field dimensions");
    engine::materials::validateEnvironment(light);
    auto& dst=light.rgba16f;
    visit([&](unsigned from,auto to) {
        if(dst[to]!=dst[to-to%4]) throw std::runtime_error("Occupied bridge integral");
        if(block[from]>=0x7c00 || (from>=(lanes-1)*band && from<lanes*band && block[from]>0x3c00))
            throw std::runtime_error("Invalid ice light sample");
    });
    visit([&](unsigned from,auto to){dst[to]=block[from];});
    grid::finish(light);
}

inline double stationAt(unsigned k) {
    if(k<emerge) return from+k*chunk;
    if(k<burst) return show+(k-emerge)*chunk;
    if(k<cool) return rapid+(k-burst)*spacing;
    return tail+(k-cool)*recovery;
}

// One texel per surface vertex for two-sided, static detail lighting.
// Dynamic or shared geometry carries a reserved fourth byte of 255.
struct Layers { Plane access,mirror,surface; };
using Header=std::array<std::uint32_t,12>;
inline Header header(const Words& block,const Layers& v) {
    const auto crc=[](const auto& data){return flood::ibl::checksum(std::as_bytes(std::span(data)));};
    return {0x32454349,words,across,along+lining,columns,lines,views,unsigned(v.surface.size()/4), // ICE2
            crc(block),crc(v.access),crc(v.mirror),crc(v.surface)};
}
inline void save(const Words& block,const Layers& v,const std::filesystem::path& path) {
    if(v.access.size()!=accessBytes || v.mirror.size()!=imageBytes || block.size()!=words ||
       v.surface.empty() || v.surface.size()%4)
        throw std::invalid_argument("Short ice sheet");
    const auto h=header(block,v);
    std::ofstream out(path,std::ios::binary);
    const auto write=[&](auto& data) {
        const auto bytes=std::as_bytes(std::span(data));
        out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
    };
    write(h);write(block);write(v.access);write(v.mirror);write(v.surface);
    out.close();
    if(!out) throw std::runtime_error("Cannot write Blue Passage lighting");
}
inline Layers load(Environment& light,const std::filesystem::path& path,std::size_t count) {
    Header h{};
    std::ifstream in(path,std::ios::binary|std::ios::ate);
    if(!in || !count || in.tellg()!=std::streamoff(sizeof(h)+words*2+accessBytes+imageBytes+count*4))
        throw std::runtime_error("Incomplete Blue Passage lighting");
    Words block(words);
    Layers v{Plane(accessBytes),Plane(imageBytes),Plane(count*4)};
    const auto read=[&](auto& data) {
        auto bytes=std::as_writable_bytes(std::span(data));
        in.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size()));
    };
    in.seekg(0);
    read(h);read(block);read(v.access);read(v.mirror);read(v.surface);
    if(!in || h!=header(block,v)) throw std::runtime_error("Damaged Blue Passage lighting");
    install(light,block);
    return v;
}
} // namespace hmh::gi::frost
