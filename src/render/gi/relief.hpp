#pragma once
#include "erg-config.hpp"
#include "flood.hpp"

namespace hmh::gi::relief {
using namespace erg;
constexpr unsigned rows=grid::rows-row0, across=rows/folds, block=grid::columns/2;
constexpr unsigned along=block*folds, count=across*along;
constexpr unsigned normal=1u<<10, levels=(1u<<12)-1;
constexpr float quantum=(hiY-loY)/levels;
static_assert(grid::columns%2==0 && across*folds==rows && across%2==1 && plate<across/2);
static_assert(hiY>loY && digits*4<=0x7c00-normal && row0>=flood::height);
static_assert(innerPitch>0 && outerPitch>=innerPitch);
using Map=std::vector<std::uint16_t>;

inline float xAt(int column) {
    const auto x=column-int(across/2);
    const auto nearCentre=std::clamp(x,-int(plate),int(plate));
    return innerPitch*nearCentre+outerPitch*(x-nearCentre);
}

inline void trace(Map& depths,const Bvh& scene,unsigned i) {
    const vec3 key=glm::normalize(sun);
    const vec3 top=hiY/key.y*key;
    const float span=(hiY-loY)/key.y;
    for(unsigned j=0;j<along;j++) {
        const float z=startZ+(j+.5f)*innerPitch;
        const auto hit=scene.intersect(top+vec3(xAt(int(i)),0,-z),-key,span);
        float t=hit ? std::clamp(1-hit.t/span,0.f,1.f) : 0.f;
        depths[i*along+j]=std::uint16_t(std::round(t*levels));
    }
}

inline size_t address(unsigned x,unsigned z,unsigned half) {
    const auto column=(z%block)*2+half;
    const auto row=row0+z/block*across+x;
    const auto tile=row/grid::side*4+column/grid::side;
    return flood::ibl::channel(grid::atlasSize,tile,column%grid::side+1,row%grid::side+1);
}

// Six strictly positive normal half words. Two bits in the choice
// of exponent range in each word. Do not touch the opaque lane.
inline void install(grid::Environment& field,const Map& depths) {
    if(field.width!=grid::atlasSize*4 || field.height!=grid::atlasSize*3 || depths.size()!=count)
        throw std::runtime_error("Invalid solar map dimensions");
    engine::materials::validateEnvironment(field);
    for(unsigned i=0;i<count;i++) {
        if(depths[i]>levels) throw std::runtime_error("Invalid solar depth");
        for(unsigned k=0;k<2;k++) {
            const auto* p=&field.rgba16f[address(i/along,i%along,k)];
            for(unsigned j=0;j<3;j++) if(p[j]<origin || p[j]>=origin+digits)
                throw std::runtime_error("Daylight field needs a new range");
        }
    }
    for(unsigned i=0;i<count;i++) {
        auto d=depths[i];
        for(unsigned k=0;k<2;k++) {
            auto* p=&field.rgba16f[address(i/along,i%along,k)];
            for(unsigned j=0;j<3;j++,d>>=2)
                p[j]=std::uint16_t(p[j]-origin+normal+(d&3u)*digits);
        }
    }
    grid::finish(field);
}
} // namespace hmh::gi::relief
