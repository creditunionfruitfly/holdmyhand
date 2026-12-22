#pragma once
#include "flood.hpp"
#include "neon.hpp"
#include "tide-config.hpp"
#include <engine/render/scene.hpp>

namespace hmh::gi::tide {
using grid::Environment;
namespace ibl=engine::materials::ibl;
constexpr unsigned rows=nx*ny, band=rows*nz, face=flood::face;
constexpr unsigned total=flood::bands*band+4*face*face;
constexpr unsigned area=across*along;
static_assert(flood::bands==9 && std::size(flood::levels)==4);
static_assert(samples>0 && contact>0 && sub>0 && sx/across==sz/along);

inline vec3 sky(vec3 ray) {
    const auto t=1-std::max(0.f,ray.y);
    return glm::mix(skyTop,skyBase,t*t*t);
}

inline vec3 position(unsigned x,unsigned y,unsigned z) {
    const auto p=start+steps*vec3(x,y,z);
    return {p.x,p.y,-p.z};
}

inline Environment allocate() {
    Environment block{total,1,std::vector<std::uint16_t>(4*total)};
    for(unsigned i=3;i<4*total;i+=4) block.rgba16f[i]=0x3c00;
    return block;
}

constexpr unsigned at(unsigned k,unsigned z,unsigned b) {
    return 4*(k*band+b*nz+z);
}
constexpr unsigned reflection(unsigned k,unsigned x,unsigned y) {
    return 4*(band*flood::bands+(k*face+y)*face+x);
}

struct Rect { unsigned x,y,w,h; };
constexpr Rect patch[]{
    {Ax,Ay,nz,4*rows},{Bx,By,nz,2*rows},{Cx,Cy,nz,2*rows},
    {Dx,Dy,rows,nz},{glossx,glossy,2*face,2*face}
};

inline auto address(unsigned k,unsigned z,unsigned b) {
    const auto& p=patch[k<4?0:k<6?1:k<8?2:3];
    if(k==8) return neon::address(p.x+b,p.y+z);
    return neon::address(p.x+z,p.y+rows*(k<4?k:k%2)+b);
}

template<class F> void visit(F fn) {
    for(unsigned k=0;k<flood::bands;k++)
        for(unsigned b=0;b<rows;b++) for(unsigned z=0;z<nz;z++)
            fn(at(k,z,b),address(k,z,b));
    for(unsigned k=0;k<4;k++)
        for(unsigned y=0;y<face;y++) for(unsigned x=0;x<face;x++)
            fn(reflection(k,x,y),neon::address(glossx+x+face*(k%2),glossy+y+face*(k/2)));
}

inline void install(Environment& field,const Environment& block) {
    if(field.width!=grid::atlasSize*4 || field.height!=grid::atlasSize*3 ||
       block.width!=total || block.height!=1 || block.rgba16f.size()!=4*total)
        throw std::invalid_argument("Riptide field dimensions");
    engine::materials::validateEnvironment(field);
    auto dst=field.rgba16f.data();
    const auto src=block.rgba16f.data();
    // Do the full preflight before changing any byte. Some adjacent
    // rectangles share a guard. Every guarded texel must be black.
    for(auto p:patch) {
        if(p.x<2 || p.y<2 || p.x+p.w+2>grid::side || p.y+p.h+2>grid::side)
            throw std::runtime_error("Beach probes outside atlas");
        for(unsigned y=p.y-2;y<p.y+p.h+2;y++) for(unsigned x=p.x-2;x<p.x+p.w+2;x++) {
            const auto a=dst+neon::address(x,y);
            if(a[0] || a[1] || a[2] || a[3]!=0x3c00)
                throw std::runtime_error("Occupied river texel in beach guard");
        }
    }
    for(unsigned i=0;i<total*4;i+=4)
        if(src[i]>=0x7c00 || src[i+1]>=0x7c00 || src[i+2]>=0x7c00 || src[i+3]!=0x3c00)
            throw std::runtime_error("Invalid beach radiance");
    visit([&](auto from,auto to){std::copy_n(src+from,4,dst+to);});
    grid::finish(field);
}

using Plane=std::vector<std::uint8_t>;
constexpr unsigned mirrorWidth=mirrorTile*mirrorViews, mirrorHeight=mirrorTile*mirrorRows;
constexpr unsigned bytesPerMirrorSheet=mirrorWidth*mirrorHeight*4;
static_assert(std::size(mirrors)==mirrorRows && mirrorViews>1);
struct Layers { Plane solar, reflections; };
using Header=std::array<std::uint32_t,9>;
inline Header header(const Environment& light,const Layers& layers) {
    return {0x32444954,total,across,along, // TID2
        ibl::checksum(std::as_bytes(std::span(light.rgba16f))),
        ibl::checksum(std::as_bytes(std::span(layers.solar))),mirrorWidth,mirrorHeight,
        ibl::checksum(std::as_bytes(std::span(layers.reflections)))};
}
inline void save(const Environment& light,const Layers& layers,const std::filesystem::path& path) {
    const auto h=header(light,layers);
    std::ofstream file(path,std::ios::binary);
    file.write(reinterpret_cast<const char*>(h.data()),sizeof(h));
    file.write(reinterpret_cast<const char*>(light.rgba16f.data()),std::streamsize(total*8));
    for(auto plane:{&layers.solar,&layers.reflections})
        file.write(reinterpret_cast<const char*>(plane->data()),std::streamsize(plane->size()));
    file.close();
    if(!file) throw std::runtime_error("Could not write beach transport");
}
inline Layers load(Environment& field,const std::filesystem::path& path) {
    Header h{};
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file || file.tellg()!=std::streamoff(sizeof(h)+total*8+4*area+bytesPerMirrorSheet))
        throw std::runtime_error("Missing or incomplete beach light");
    auto light=allocate();
    Layers layers{Plane(4*area),Plane(bytesPerMirrorSheet)};
    file.seekg(0).read(reinterpret_cast<char*>(h.data()),sizeof(h));
    file.read(reinterpret_cast<char*>(light.rgba16f.data()),std::streamsize(total*8));
    for(auto plane:{&layers.solar,&layers.reflections})
        file.read(reinterpret_cast<char*>(plane->data()),std::streamsize(plane->size()));
    if(!file || h!=header(light,layers)) throw std::runtime_error("Damaged beach light");
    install(field,light);
    return layers;
}
} // namespace hmh::gi::tide
