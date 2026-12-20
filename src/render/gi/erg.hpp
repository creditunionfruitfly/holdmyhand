#pragma once
#include "flood.hpp"
#include "erg-config.hpp"
#include "road.hpp"
#include "relief.hpp"
#include "sahara-config.hpp"

namespace hmh::gi::erg {
using grid::Environment;
namespace ibl = engine::materials::ibl;
constexpr unsigned height = nx*ny, row = flood::bands*nz;
constexpr unsigned glossy = flood::face*std::size(flood::levels);
constexpr unsigned total = row*height+glossy*flood::face;
static_assert(flood::bands==9 && height*2<=flood::height);
static_assert(first>=flood::last+flood::nz && first+2*nz<=flood::gloss);
static_assert(second>=flood::gloss+glossy && second+nz<=3*grid::side);
static_assert(left>grid::narrow.intervals() && left>grid::farField.x+grid::farField.intervals());
static_assert(top>=grid::belowL2 && left+std::max(3*nz,glossy)<=grid::side);
static_assert(top+height+flood::face<=grid::side);

inline vec3 position(unsigned x,unsigned y,unsigned z) {
    const vec3 p=start+steps*vec3(x,y,z);
    return {p.x,p.y,-p.z};
}

inline float phase(double metres) {
    return float(glm::smoothstep(sahara::start,sahara::end,metres));
}

inline vec3 key(double metres) {
    const auto t=phase(metres);
    if(t<=0) return sunlight();
    return glm::normalize(glm::mix(sunlight(),glm::normalize(sun),t));
}

inline vec3 sky(vec3 ray) {
    const auto l=glm::normalize(sun);
    const auto cosine=std::max(0.f,glm::dot(l,ray));
    const auto c2=cosine*cosine;
    const auto blend=1-std::clamp(ray.y,0.f,1.f);
    const auto c8=c2*c2*c2*c2;
    const auto edge=blend*blend*blend;
    return glm::mix(skyTop,skyBase,edge*edge*edge)+dust*(c8*c8*c8*c8);
}

inline Environment allocate() {
    Environment block{total,1,std::vector<std::uint16_t>(total*4)};
    for(size_t i=3;i<block.rgba16f.size();i+=4) block.rgba16f[i]=0x3c00;
    return block;
}

inline unsigned at(unsigned k,unsigned z,unsigned b) {
    return 4*(b*row+k*nz+z);
}

inline unsigned glossyAt(unsigned level,unsigned x,unsigned y) {
    return 4*(row*height+glossy*y+level*flood::face+x);
}

constexpr unsigned line(unsigned k,unsigned y) {
    return y+(k==2 || k==3 || k==5 ? height : 0);
}

inline auto address(unsigned k,unsigned x,unsigned y) {
    if (k<6) {
        const auto column=k<4 ? first+(k%2)*nz : second;
        return std::size_t(flood::address(column+x,line(k,y)));
    }
    return std::size_t(ibl::channel(grid::atlasSize,10,left+1+(k-6)*nz+x,top+y+1));
}

inline auto glance(unsigned x,unsigned y) {
    return ibl::channel(grid::atlasSize,10,left+x+1,top+height+y+1);
}

template<class F> void visit(F f) {
    for(unsigned k=0;k<flood::bands;++k)
        for(unsigned y=0;y<height;++y) for(unsigned z=0;z<nz;++z)
            f(at(k,z,y),address(k,z,y),k<6 ? flood::address(flood::reference,line(k,y)) : 0);
    for(unsigned y=0;y<flood::face;++y)
        for(unsigned x=0;x<glossy;++x) f(glossyAt(0,x,y),glance(x,y),0);
}

// Reject any overlap with the existing fields, including a changed
// projection, before touching the first destination pixel.
inline void install(Environment& field,const Environment& block) {
    if(field.width!=grid::atlasSize*4 || field.height!=grid::atlasSize*3 ||
       block.width!=total || block.height!=1 || block.rgba16f.size()!=4*total)
        throw std::invalid_argument("Salt Road field size");
    engine::materials::validateEnvironment(field);
    const auto src=block.rgba16f.data();
    auto dst=field.rgba16f.data();
    visit([&](auto from,auto to,auto ref){
        const auto p=src+from;
        constexpr std::uint16_t blank[4]{0,0,0,0x3c00};
        if(!std::equal(dst+to,dst+to+4,ref?dst+ref:blank))
            throw std::runtime_error("Salt Road field overlap");
        if(p[0]>=0x7c00 || p[1]>=0x7c00 || p[2]>=0x7c00 || p[3]!=0x3c00)
            throw std::runtime_error("Invalid Salt Road light");
    });
    visit([&](auto from,auto to,auto){std::copy_n(src+from,4,dst+to);});
    grid::finish(field);
}

using Header=std::array<std::uint32_t,6>;
inline Header header(const Environment& block,const relief::Map& depth) {
    return {0x32475245,total,relief::across,relief::along, // ERG2
            ibl::checksum(std::as_bytes(std::span(block.rgba16f))),
            ibl::checksum(std::as_bytes(std::span(depth)))};
}

inline void save(const Environment& block,const relief::Map& depth,const std::filesystem::path& path) {
    const auto h=header(block,depth);
    std::ofstream file(path,std::ios::binary);
    file.write(reinterpret_cast<const char*>(h.data()),sizeof(h));
    file.write(reinterpret_cast<const char*>(block.rgba16f.data()),std::streamsize(total*8));
    file.write(reinterpret_cast<const char*>(depth.data()),std::streamsize(relief::count*2));
    file.close();
    if(!file) throw std::runtime_error("Cannot write Salt Road light");
}

inline void load(Environment& field,const std::filesystem::path& path) {
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    Header h{};
    if(!file || file.tellg()!=std::streamoff(sizeof(h)+total*8+relief::count*2))
        throw std::runtime_error("Missing or incomplete Salt Road light");
    auto block=allocate();
    relief::Map depth(relief::count);
    file.seekg(0).read(reinterpret_cast<char*>(h.data()),sizeof(h));
    file.read(reinterpret_cast<char*>(block.rgba16f.data()),std::streamsize(total*8));
    file.read(reinterpret_cast<char*>(depth.data()),std::streamsize(relief::count*2));
    if(!file || h!=header(block,depth)) throw std::runtime_error("Invalid Salt Road light");
    install(field,block);
    relief::install(field,depth);
}
} // namespace hmh::gi::erg
