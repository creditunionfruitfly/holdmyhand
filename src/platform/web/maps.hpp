#pragma once
#include <engine/render/map-charges.hpp>
#include <array>
#include <cstring>
#include <vector>

#define BCDECDEF static inline
#define BCDEC_IMPLEMENTATION
#include "vendor/bcdec.h"
#undef BCDEC_IMPLEMENTATION
#undef BCDECDEF

namespace hmh::web {
namespace r=engine::render;

// BC7 uses 16 bytes for sixteen texels. Expanding the next authored
// mip to four bytes per texel fits in the same GPU memory. Never sample
// an already expanded level to construct another. The desktop packs,
// normal maps, alpha masks and transfer functions stay intact.
inline bool expand(r::Texture& t) {
    using enum r::Format;
    if(t.format!=bc7 && t.format!=bc7srgb) return false;
    r::map_detail::charge(t);
    constexpr unsigned side=4,block=16,channels=4;
    const unsigned start=t.levels>1 ? 1 : 0;
    std::size_t cursor=start ? std::size_t(t.width/side)*(t.height/side)*block : 0;
    const auto extent=[&](unsigned n,unsigned mip){return std::max(1u,n>>mip);};
    std::size_t bytes=0;
    for(unsigned mip=start;mip<t.levels;++mip)
        bytes+=std::size_t(extent(t.width,mip))*extent(t.height,mip)*channels;
    std::vector<std::uint8_t> out(bytes);
    std::size_t offset=0;
    for(unsigned mip=start;mip<t.levels;++mip) {
        const auto w=extent(t.width,mip),h=extent(t.height,mip);
        for(unsigned y=0;y<h;y+=side) for(unsigned x=0;x<w;x+=side) {
            std::array<std::uint8_t,side*side*channels> pixels;
            bcdec_bc7(t.bytes.data()+cursor,pixels.data(),side*channels);
            cursor+=block;
            // The last narrow mips can share a block with padding.
            for(unsigned j=0;j<std::min(side,h-y);++j)
                std::memcpy(out.data()+offset+((y+j)*w+x)*channels,
                            pixels.data()+j*side*channels,std::min(side,w-x)*channels);
        }
        offset+=std::size_t(w)*h*channels;
    }
    t.width=extent(t.width,start);
    t.height=extent(t.height,start);
    t.levels-=start;
    t.format=t.format==bc7 ? rgba8 : srgb8;
    t.bytes=std::move(out);
    return true;
}

inline r::Scene& unpackMaps(r::Scene& s) {
    for(auto& t:s.textures) expand(t);
    return s;
}
} // namespace hmh::web
