#pragma once
#include "tide.hpp"
#include "erg.hpp"
#include "ember-config.hpp"
#include <glm/gtc/packing.hpp>

namespace hmh::gi::ember {
using grid::Environment;
using tide::Plane;
namespace ibl=engine::materials::ibl;
constexpr unsigned rows=nx*ny, band=rows*nz, face=flood::face;
constexpr unsigned total=flood::bands*band+4*face*face;
constexpr unsigned area=across*along;
static_assert(flood::bands==9 && std::size(flood::levels)==4 && std::size(bands)==flood::bands*ny);
static_assert(half*2-1==nz && row==flood::height && row+nx*2==erg::row0);
static_assert(samples>0 && contact>0 && sub>0 && sx/across==sz/along);
static_assert(first==10 && last==9 && ax+3*face<=grid::side && ay+face<=grid::side);
static_assert(ax>=erg::left+erg::glossy && ay>=erg::top+erg::height);
static_assert(bx>=neon::left+neon::gloss && by>=neon::top+3*neon::height);
static_assert(bx+face<=grid::side && by+face<=grid::side);

inline vec3 position(unsigned x,unsigned y,unsigned z) {
    const auto p=start+steps*vec3(x,y,z);
    return {p.x,p.y,-p.z};
}

inline Environment allocate() {
    Environment e{total,1,std::vector<std::uint16_t>(4*total)};
    for(unsigned i=3;i<4*total;i+=4) e.rgba16f[i]=0x3c00;
    return e;
}
constexpr unsigned at(unsigned k,unsigned z,unsigned b) {
    return 4*(k*band+b*nz+z);
}
constexpr unsigned reflection(unsigned k,unsigned x,unsigned y) {
    return 4*(band*flood::bands+(k*face+y)*face+x);
}

// Copy the centre station into both halves. A bilinear footprint
// through the join can always stay within its own run of replicas.
template<class Fn> void visit(Fn fn) {
    for(unsigned k=0;k<flood::bands;k++) for(unsigned i=0;i<ny;i++) {
        const auto& strip=bands[k*ny+i];
        for(unsigned j=0;j<2;j++) for(unsigned x=0;x<nx;x++) {
            const auto y=strip.y+j*nx+x;
            for(unsigned z=0;z<half;z++)
                fn(at(k,z+j*(half-1),x+nx*i),flood::address(strip.x+z,y),
                   flood::address(flood::reference,y));
        }
    }
    for(unsigned k=0;k<4;k++) for(unsigned y=0;y<face;y++) for(unsigned x=0;x<face;x++) {
        const auto to=k<3 ? ibl::channel(grid::atlasSize,first,ax+face*k+x+1,ay+y+1) :
                            ibl::channel(grid::atlasSize,last,bx+x+1,by+y+1);
        fn(reflection(k,x,y),to,0);
    }
}

inline void install(Environment& field,const Environment& block) {
    if(field.width!=grid::atlasSize*4 || field.height!=grid::atlasSize*3 ||
       block.width!=total || block.height!=1 || block.rgba16f.size()!=4*total)
        throw std::invalid_argument("Inland light dimensions");
    engine::materials::validateEnvironment(field);
    const auto dst=field.rgba16f.data();
    const auto src=block.rgba16f.data();
    const auto word=glm::packHalf1x16(threshold);
    // In these ten rows only, a low red value selects the intact
    // reference column in mapSun. Prove both bounds before publishing.
    for(unsigned y=row;y<erg::row0;y++) for(unsigned x=0;x<grid::columns;x++)
        if(dst[flood::address(x,y)]<word) throw std::runtime_error("Paris depth overlaps a band");
    visit([&](auto from,auto to,std::size_t reference){
        const auto* p=src+from;
        if(p[0]>=0x7c00 || p[1]>=0x7c00 || p[2]>=0x7c00 || p[3]!=0x3c00)
            throw std::runtime_error("Invalid bush light");
        constexpr std::uint16_t dark[]{0,0,0,0x3c00};
        const auto* expected=reference ? dst+reference : dark;
        if(!std::equal(expected,expected+4,dst+to) || (reference && p[0]>=word))
            throw std::runtime_error("Occupied inland light slot");
    });
    visit([&](auto from,auto to,auto){std::copy_n(src+from,4,dst+to);});
    grid::finish(field);
}

using Header=std::array<std::uint32_t,6>;
inline Header header(const Environment& e,const Plane& sunMap) {
    return {0x31424d45,total,across,along, // EMB1
        ibl::checksum(std::as_bytes(std::span(e.rgba16f))),
        ibl::checksum(std::as_bytes(std::span(sunMap)))};
}
inline void save(const Environment& e,const Plane& sunMap,const std::filesystem::path& path) {
    const auto h=header(e,sunMap);
    std::ofstream file(path,std::ios::binary);
    file.write(reinterpret_cast<const char*>(h.data()),sizeof(h));
    file.write(reinterpret_cast<const char*>(e.rgba16f.data()),std::streamsize(total*8));
    file.write(reinterpret_cast<const char*>(sunMap.data()),std::streamsize(sunMap.size()));
    file.close();
    if(!file) throw std::runtime_error("Cannot write inland light");
}
inline Plane load(Environment& field,const std::filesystem::path& path) {
    Header h{};
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file || file.tellg()!=std::streamoff(sizeof(h)+total*8+4*area))
        throw std::runtime_error("Incomplete inland light");
    auto e=allocate();
    Plane sunMap(4*area);
    file.seekg(0).read(reinterpret_cast<char*>(h.data()),sizeof(h));
    file.read(reinterpret_cast<char*>(e.rgba16f.data()),std::streamsize(total*8));
    file.read(reinterpret_cast<char*>(sunMap.data()),std::streamsize(4*area));
    if(!file || h!=header(e,sunMap)) throw std::runtime_error("Damaged inland light");
    install(field,e);
    return sunMap;
}
} // namespace hmh::gi::ember
