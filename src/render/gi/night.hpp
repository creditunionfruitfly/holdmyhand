#pragma once
#include "night-config.hpp"
#include "flood.hpp"
#include "tide.hpp"
#include <glm/gtc/packing.hpp>

namespace hmh::gi::night {
using grid::Environment;
using tide::Plane;
using flood::ibl::channel;
constexpr unsigned station=nx*ny, band=nz*station, filtered=face*face;
constexpr unsigned total=flood::bands*band+filtered*std::size(flood::levels);
constexpr unsigned accessBytes=across*along*4, imageBytes=columns*lines*views*4;
static_assert(flood::bands==9 && std::size(flood::levels)==4);
static_assert(rim==4*grid::integralSide && rim+nx<grid::side);
static_assert(strip*nz==rim && strip*4>=ny*flood::bands);
static_assert(gloss>=grid::side && gloss+face<=flood::second && 4*face<flood::height);

// Reflection tiles 8 and 9 each end with six fully unused columns
// and rows after the 4x4 array of Paris lighting blocks. A strip holds
// seven curves. Do the identical transpose on the device.
constexpr unsigned at(unsigned k,unsigned z,unsigned x,unsigned y) {
    return 4*(k*band+(x+nx*y)*nz+z);
}
constexpr unsigned reflection(unsigned k,unsigned x,unsigned y) {
    return 4*(band*flood::bands+k*filtered+y*face+x);
}
inline auto address(unsigned k,unsigned z,unsigned x,unsigned y) {
    const unsigned row=k*ny+y, edge=row/strip;
    const unsigned u=(row%strip)*nz+z, v=rim+x;
    return channel(grid::atlasSize,8+edge/2,1+(edge%2?v:u),1+(edge%2?u:v));
}
inline auto glossy(unsigned k,unsigned x,unsigned y) {
    return flood::address(gloss+x,k*face+y);
}
inline Environment allocate() {
    Environment result{total,1,std::vector<std::uint16_t>(4*total)};
    for(unsigned i=3;i<4*total;i+=4) result.rgba16f[i]=0x3c00;
    return result;
}

template<class Visit> void visit(Visit fn) {
    for(unsigned k=0;k<flood::bands;k++) for(unsigned j=0;j<ny;++j)
        for(unsigned i=0;i<nx;i++) for(unsigned z=0;z<nz;++z)
            fn(at(k,z,i,j),address(k,z,i,j),0);
    for(unsigned k=0;k<4;k++) for(unsigned y=0;y<face;y++) for(unsigned x=0;x<face;x++)
        fn(reflection(k,x,y),glossy(k,x,y),flood::address(flood::reference,k*face+y));
}

inline void install(Environment& light,const Environment& block) {
    if(light.width!=grid::atlasSize*4 || light.height!=grid::atlasSize*3 ||
       block.width!=total || block.height!=1 || block.rgba16f.size()!=total*4)
        throw std::invalid_argument("Neva light dimensions");
    engine::materials::validateEnvironment(light);
    const auto* src=block.rgba16f.data();
    auto* dst=light.rgba16f.data();
    // Check all the following bytes before changing any of them.
    visit([&](auto from,auto to,std::size_t ref){
        const auto* v=src+from;
        constexpr std::uint16_t dark[]{0,0,0,0x3c00};
        const auto* expected=ref ? dst+ref : dark;
        if(!std::equal(expected,expected+4,dst+to))
            throw std::runtime_error("Occupied White Night light region");
        if(v[0]>=0x7c00 || v[1]>=0x7c00 || v[2]>=0x7c00 || v[3]!=0x3c00)
            throw std::runtime_error("Invalid White Night light sample");
    });
    visit([&](auto from,auto to,auto){std::copy_n(src+from,4,dst+to);});
    grid::finish(light);
}

// The red and green lanes hold direct access and short-range sky
// visibility on the ground. Blue and alpha record two higher receivers.
// The mirror is a strip of reflected, depth-bearing eye panoramas.
struct Layers { Plane access,mirror; };
using Header=std::array<std::uint32_t,10>;
inline Header header(const Environment& e,const Layers& v) {
    return {0x314c4857,total,across,along,columns,lines,views, // WHL1
        flood::ibl::checksum(std::as_bytes(std::span(e.rgba16f))),
        flood::ibl::checksum(std::as_bytes(std::span(v.access))),
        flood::ibl::checksum(std::as_bytes(std::span(v.mirror)))};
}
inline void save(const Environment& e,const Layers& v,const std::filesystem::path& path) {
    if(v.access.size()!=accessBytes || v.mirror.size()!=imageBytes || e.rgba16f.size()!=4*total)
        throw std::invalid_argument("Short White Night plane");
    auto h=header(e,v);
    std::ofstream out(path,std::ios::binary);
    out.write(reinterpret_cast<const char*>(h.data()),sizeof(h));
    out.write(reinterpret_cast<const char*>(e.rgba16f.data()),total*8);
    out.write(reinterpret_cast<const char*>(v.access.data()),accessBytes);
    out.write(reinterpret_cast<const char*>(v.mirror.data()),imageBytes);
    out.close();
    if(!out) throw std::runtime_error("Cannot write White Night field");
}
inline Layers load(Environment& light,const std::filesystem::path& path) {
    Header h{};
    std::ifstream in(path,std::ios::binary|std::ios::ate);
    if(!in || in.tellg()!=std::streamoff(sizeof(h)+total*8+accessBytes+imageBytes))
        throw std::runtime_error("Incomplete White Night field");
    auto block=allocate();
    Layers v{Plane(accessBytes),Plane(imageBytes)};
    in.seekg(0).read(reinterpret_cast<char*>(h.data()),sizeof(h));
    in.read(reinterpret_cast<char*>(block.rgba16f.data()),total*8);
    in.read(reinterpret_cast<char*>(v.access.data()),accessBytes);
    in.read(reinterpret_cast<char*>(v.mirror.data()),imageBytes);
    if(!in || header(block,v)!=h) throw std::runtime_error("Damaged White Night field");
    install(light,block);
    return v;
}
} // namespace hmh::gi::night
