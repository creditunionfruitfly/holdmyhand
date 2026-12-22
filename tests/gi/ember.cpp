#include "render/gi/inland.hpp"
#include "render/gi/smoke.hpp"
#include <engine/assets/pack.hpp>
#include <iostream>
#include <source_location>

using namespace hmh::gi;
static void check(bool ok,const std::source_location& at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Ember Creek light check at line "+std::to_string(at.line()));
}
int main(int argc,char** argv) {
    check(argc==2);
    const std::filesystem::path root(argv[1]);
    auto field=grid::load(root/"paris-light.pack");
    flood::load(field,root/"temple-light.pack");
    erg::load(field,root/"sahara-light.pack");
    neon::load(field,root/"tokyo-light.pack");
    const auto tideMap=tide::load(field,root/"miami-light.pack").solar;
    const auto before=field.rgba16f;
    auto block=ember::allocate();
    const auto reject=[&]{
        try {ember::install(field,block);}
        catch(const std::runtime_error&){return true;}
        return false;
    };
    // The depth discriminator and all four reflection maps are guarded
    // before publication. Even failure in the last pixel must be atomic.
    const auto p=flood::address(ember::bands[0].x,ember::row);
    field.rgba16f[p]^=1;
    check(reject());
    field.rgba16f[p]^=1;
    block.rgba16f.front()=glm::packHalf1x16(ember::threshold);
    check(reject() && field.rgba16f==before);
    block.rgba16f.front()=0;
    block.rgba16f.back()=0;
    check(reject() && field.rgba16f==before);
    for(unsigned i=0;i<ember::total;i++)
        ember::ibl::store(block,4*i,vec3(1,1+i%grid::side,1+i/grid::side));
    ember::install(field,block);
    std::vector<unsigned> copies(ember::total);
    std::vector<bool> used(before.size()/4);
    ember::visit([&](auto src,auto dst,std::size_t reference) {
        check(!used.at(dst/4));
        used[dst/4]=true;
        copies.at(src/4)++;
        const auto v=&field.rgba16f[dst];
        check(std::equal(v,v+4,&block.rgba16f[src]));
        if(reference) {
            // The intact depth sampled by the Paris shader must be the
            // precise value it would have seen before the installation.
            check(!used[reference/4]);
            check(std::equal(&before[dst],&before[dst]+4,&field.rgba16f[reference]));
        }
    });
    for(unsigned i=0;i<copies.size();i++) {
        const bool joint=i<ember::band*flood::bands && i%ember::nz==ember::half-1;
        check(copies[i]==(joint ? 2u : 1u));
    }
    for(unsigned tile=0;tile<12;++tile) for(unsigned y=0;y<grid::side;++y)
        for(unsigned x=0;x<grid::side;++x) {
            const auto i=ember::ibl::channel(grid::atlasSize,tile,x+1,y+1);
            if(!used[i/4]) check(std::equal(&before[i],&before[i]+4,&field.rgba16f[i]));
        }
    field.rgba16f=before;
    auto kit=engine::assets::loadScene(root/"australia.pack",{.validateSurface=true});
    auto slot=ember::bind(kit,ember::load(field,root/"australia-light.pack"));
    const auto& map=kit.textures.at(slot);
    check(map.width==ember::across && map.height==ember::along);
    for(const auto& m:kit.materials)
        check((m.orm==int(slot))==ember::receiver(m.name));
    const auto dome=smoke::load(root/"australia-sky.pack");
    check(smoke::sample(dome,vec3(0,0,1))==smoke::sample(dome,vec3(-0.f,0,1)));
    namespace a=hmh::australia;
    check(ember::key(a::start)==tide::key(a::start));
    check(glm::length(ember::key(a::end)-glm::normalize(ember::sun))<float(a::joint));
    auto hidden=map.bytes;
    for(unsigned j=2;j<hidden.size();j+=4) hidden[j]=hidden[j+1]=255;
    check(ember::shade(tideMap,hidden,vec3(0),a::end)==float(0xffffff));
    check(ember::shade(tideMap,hidden,vec3(0),a::start)==tide::shade(tideMap,vec3(0),a::start));
    unsigned daylight=0,shelter=0;
    for(double d=a::end;d<a::last;d+=a::joint) {
        const auto cover=ember::shade(tideMap,map.bytes,vec3(0),d);
        if(cover>0) shelter++;
        if(cover==0) daylight++;
    }
    check(daylight && shelter);
    std::cout<<ember::band<<" inland probes and four reflection maps verified after all five stages.\n";
}
