#pragma once
#include "flood.hpp"
#include "neon-config.hpp"
#include <engine/render/scene.hpp>
#include <cstring>

namespace hmh::gi::neon {
using grid::Environment;
namespace ibl = engine::materials::ibl;
constexpr unsigned height=nx*ny, band=nz*height;
constexpr unsigned gloss=flood::face*std::size(flood::levels);
constexpr unsigned total=band*flood::bands+gloss*flood::face;
constexpr unsigned width=columns*cols, lines=tiles/columns*rows;
static_assert(flood::bands==9 && tiles%columns==0 && taps>0);
static_assert(left>2*grid::integralSide && top>3*grid::integralSide);
static_assert(left+std::max(3*nz,gloss)<grid::side && top+height*3+flood::face<grid::side);

inline vec3 sky(vec3 ray) {
    const float edge=1-std::clamp(ray.y,0.f,1.f);
    const float square=edge*edge;
    return glm::mix(skyTop,skyBase,square*square);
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

constexpr unsigned glossyAt(unsigned k,unsigned x,unsigned y) {
    return 4*(band*flood::bands+gloss*y+flood::face*k+x);
}

inline auto address(unsigned x,unsigned y) {
    return ibl::channel(grid::atlasSize,9,x+1,y+1);
}

template<class F> void visit(F f) {
    for(unsigned k=0;k<flood::bands;++k)
        for(unsigned y=0;y<height;++y) for(unsigned z=0;z<nz;++z)
            f(at(k,z,y),address(left+k%3*nz+z,top+k/3*height+y));
    for(unsigned y=0;y<flood::face;++y) for(unsigned x=0;x<gloss;++x)
        f(glossyAt(0,x,y),address(left+x,top+3*height+y));
}

inline void install(Environment& field,const Environment& block) {
    if(field.width!=grid::atlasSize*4 || field.height!=grid::atlasSize*3 ||
       block.width!=total || block.height!=1 || block.rgba16f.size()!=4*total)
        throw std::invalid_argument("Electric Rain field dimensions");
    engine::materials::validateEnvironment(field);
    const auto src=block.rgba16f.data();
    auto dst=field.rgba16f.data();
    // The river shader returns zero throughout this quadrant. Check its
    // entire footprint, including the bilinear guard, before writing.
    for(unsigned y=top-2;y<grid::side;++y) for(unsigned x=left-2;x<grid::side;++x) {
        const auto p=dst+address(x,y);
        if(p[0] || p[1] || p[2] || p[3]!=0x3c00)
            throw std::runtime_error("Occupied river field");
    }
    for(unsigned i=0;i<4*total;i+=4) {
        const auto p=src+i;
        if(p[0]>=0x7c00 || p[1]>=0x7c00 || p[2]>=0x7c00 || p[3]!=0x3c00)
            throw std::runtime_error("Invalid Tokyo radiance");
    }
    visit([&](auto from,auto to){std::copy_n(src+from,4,dst+to);});
    grid::finish(field);
}

inline Environment eyes() {
    return {width,lines,std::vector<std::uint16_t>(4*width*lines)};
}

constexpr unsigned reflected(unsigned station,unsigned x,unsigned y) {
    return 4*((station%columns)*cols+x+width*(station/columns*rows+y));
}

using Header=std::array<std::uint32_t,6>;
inline Header header(const Environment& block,const Environment& road) {
    return {0x314e4152,total,width,lines, // RAN1
            ibl::checksum(std::as_bytes(std::span(block.rgba16f))),
            ibl::checksum(std::as_bytes(std::span(road.rgba16f)))};
}

inline void save(const Environment& block,const Environment& road,const std::filesystem::path& path) {
    const auto h=header(block,road);
    std::ofstream file(path,std::ios::binary);
    file.write(reinterpret_cast<const char*>(h.data()),sizeof(h));
    for(const auto* src:{&block,&road})
        file.write(reinterpret_cast<const char*>(src->rgba16f.data()),std::streamsize(src->rgba16f.size()*2));
    file.close();
    if(!file) throw std::runtime_error("Cannot write Tokyo light");
}

inline engine::render::Texture load(Environment& field,const std::filesystem::path& path) {
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    Header h{};
    if(!file || file.tellg()!=std::streamoff(sizeof(h)+(total+width*lines)*8))
        throw std::runtime_error("Missing or incomplete Tokyo light");
    auto block=allocate(), road=eyes();
    file.seekg(0).read(reinterpret_cast<char*>(h.data()),sizeof(h));
    for(auto* dst:{&block,&road})
        file.read(reinterpret_cast<char*>(dst->rgba16f.data()),std::streamsize(dst->rgba16f.size()*2));
    if(!file || h!=header(block,road)) throw std::runtime_error("Damaged Tokyo light");
    const auto* p=road.rgba16f.data();
    for(unsigned i=0;i<width*lines*4;++i)
        if(p[i]>=0x7c00 || ((i%4)==3 && !(p[i] && glm::unpackHalf2x16(p[i]).x<=depth)))
            throw std::runtime_error("Invalid wet road reflection");
    engine::render::Texture map{"Reflected street",width,lines,1,engine::render::Format::rgba16f,{}};
    map.bytes.resize(width*lines*8);
    std::memcpy(map.bytes.data(),p,map.bytes.size());
    install(field,block);
    return map;
}
// Upload once. Use the unused lower half of the expanded linear road
// texture so paint and tarmac need no extra bindings or pipeline variants.
inline void attach(engine::render::Texture& road,const std::filesystem::path& path) {
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    std::array<std::uint32_t,4> h{};
    if(!file || file.tellg()!=std::streamoff(sizeof(h)+width*lines*4) ||
       road.width!=width || road.height!=lines || road.format!=engine::render::Format::rgba16f ||
       road.bytes.size()!=width*lines*8)
        throw std::runtime_error("Incomplete crossing images");
    std::vector<std::uint8_t> pixels(width*lines*4);
    file.seekg(0).read(reinterpret_cast<char*>(h.data()),sizeof(h));
    file.read(reinterpret_cast<char*>(pixels.data()),std::streamsize(pixels.size()));
    if(!file || h[0]!=0x31434d48 || h[1]!=width || h[2]!=lines ||
       h[3]!=ibl::checksum(std::as_bytes(std::span(pixels))))
        throw std::runtime_error("Damaged wet crossings");
    std::array<std::uint16_t,256> half{};
    for(unsigned i=0;i<half.size();++i) half[i]=std::uint16_t(glm::packHalf2x16({i/255.f,0}));
    const auto start=road.bytes.size();
    road.bytes.resize(start*2);
    road.height*=2;
    for(unsigned i=0;i<pixels.size();++i)
        std::memcpy(road.bytes.data()+start+2*i,&half[pixels[i]],2);
}
} // namespace hmh::gi::neon
