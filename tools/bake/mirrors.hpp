#pragma once
#include "set.hpp"
#include "render/gi/tide.hpp"
#include <future>
#include <numbers>

namespace hmh::gi::tide {
// Sea reflections viewed from the mirrored eye. The runtime projects the
// true ray on this tilted plane and blends adjacent azimuths. Premultiplying
// by coverage keeps the subpixel railings dark against a bright sky.
inline void view(const Tracer& tracer,Plane& plate,unsigned row,unsigned column) {
    const auto& subject=mirrors[row];
    const float angle=column*std::numbers::pi_v<float>/(mirrorViews-1);
    const float s=std::sin(angle), c=std::cos(angle);
    const vec3 d=glm::normalize(vec3(s,s*subject.elevation/subject.lateral,-c));
    const vec3 r(c,0,s), v=glm::cross(r,d);
    const vec3 p=vec3(0,subject.centre,0)-d*mirrorSpan;
    constexpr auto side=mirrorTile*sub;
    for(unsigned y=0;y<mirrorTile;++y) for(unsigned x=0;x<mirrorTile;++x) {
        const auto address=(row*mirrorTile+y)*mirrorWidth+column*mirrorTile+x;
        auto out=plate.data()+4*address;
        vec3 light(0);
        unsigned covered=0;
        for(unsigned j=0;j<sub*sub;++j) {
            const vec3 startPoint=p+mirrorSpan*(
                r*((x*sub+j%sub+.5f)/side-.5f)+v*((y*sub+j/sub+.5f)/side-.5f));
            if(!tracer.surfaces().blocked(startPoint,d)) continue;
            const auto ray=(address*sub*sub+j)%transport::paths;
            light+=glm::min(tracer.radiance(startPoint,d,ray),vec3(mirrorGain));
            ++covered;
        }
        for(int k=0;k<3;++k) out[k]=std::uint8_t(std::round(light[k]*(255/(sub*sub*mirrorGain))));
        out[3]=std::uint8_t(std::round(covered*255.f/(sub*sub)));
    }
}

inline Plane reflect(engine::render::Scene& stage,const Lighting& light,unsigned workers) {
    Plane result(bytesPerMirrorSheet);
    const auto all=stage.draws;
    for(unsigned row=0;row<mirrorRows;++row) {
        const auto& subject=mirrors[row];
        stage.draws.clear();
        bool main=false, accessory=!*subject.extra;
        vec3 centre(0);
        for(auto draw:all) {
            const auto& node=stage.nodes[draw.node];
            if(node.name==subject.node) {
                centre=vec3(node.world[3]);
                main=true;
            } else if(*subject.extra && node.name==subject.extra) accessory=true;
            else continue;
            stage.draws.push_back(draw);
        }
        if(!main || !accessory) throw std::runtime_error("Missing reflection for "+std::string(subject.node));
        auto shape=bake::geometry(stage,paint,true);
        for(auto& t:shape) {
            t.a-=centre;
            t.b-=centre;
            t.c-=centre;
        }
        const Tracer tracer(std::move(shape),light);
        std::vector<std::future<void>> tasks;
        for(unsigned i=0;i<std::min(workers,mirrorViews);++i)
            tasks.emplace_back(std::async(std::launch::async,[&,i]{
                for(unsigned j=i;j<mirrorViews;j+=workers) view(tracer,result,row,j);
            }));
        for(auto& task:tasks) task.get();
    }
    stage.draws=all;
    return result;
}
} // namespace hmh::gi::tide
