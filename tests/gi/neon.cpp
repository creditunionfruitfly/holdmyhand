#include "render/gi/erg.hpp"
#include "render/gi/neon.hpp"
#include <iostream>

using namespace hmh::gi;
void check(bool ok) {
    if(!ok) throw std::runtime_error("Electric Rain atlas collision");
}

int main(int argc,char** argv) {
    check(argc==2);
    const auto root=std::filesystem::path(argv[1]);
    auto field=grid::load(root/"paris-light.pack");
    flood::load(field,root/"temple-light.pack");
    erg::load(field,root/"sahara-light.pack");
    const auto before=field.rgba16f;
    auto block=neon::allocate();
    const auto reject=[&]{
        try {neon::install(field,block);}
        catch(const std::runtime_error&){return true;}
        return false;
    };
    const auto guard=neon::address(neon::left-2,neon::top-2);
    field.rgba16f[guard]=1;
    check(reject());
    field.rgba16f[guard]=0;
    block.rgba16f.back()=0;
    check(reject() && field.rgba16f==before);
    for(unsigned i=0;i<neon::total;i++)
        neon::ibl::store(block,4*i,vec3(1+i%grid::side,1+i/grid::side,1));
    neon::install(field,block);

    std::vector<bool> used(before.size()/4), seen(neon::total), mirrors(neon::width*neon::lines);
    neon::visit([&](auto src,auto dst){
        check(!used.at(dst/4) && !seen.at(src/4));
        seen[src/4]=used[dst/4]=true;
        const auto v=&block.rgba16f[src];
        check(std::equal(v,v+4,&field.rgba16f[dst]));
    });
    for(unsigned tile=0;tile<12;++tile) for(unsigned y=0;y<grid::side;++y)
        for(unsigned x=0;x<grid::side;++x) {
            const auto i=neon::ibl::channel(grid::atlasSize,tile,x+1,y+1);
            if(used[i/4]){
                check(tile==9 && x>=neon::left && y>=neon::top);
                check(!before[i] && !before[i+1] && !before[i+2]);
            } else check(std::equal(&before[i],&before[i]+4,&field.rgba16f[i]));
        }
    for(unsigned i=0;i<neon::tiles;++i) for(unsigned y=0;y<neon::rows;++y)
        for(unsigned x=0;x<neon::cols;++x) {
            const auto offset=neon::reflected(i,x,y)/4;
            check(!mirrors.at(offset));
            mirrors[offset]=true;
        }
    check(std::ranges::find(mirrors,false)==mirrors.end());
    check(std::ranges::find(seen,false)==seen.end());
    field.rgba16f=before;
    auto road=neon::load(field,root/"tokyo-light.pack");
    check(road.width==neon::width && road.height==neon::lines &&
          road.format==engine::render::Format::rgba16f && road.bytes.size()==neon::width*neon::lines*8);
    auto copy=road.bytes;
    neon::attach(road,root/"scramble-light.pack");
    check(road.height==2*neon::lines && road.bytes.size()==copy.size()*2);
    check(std::equal(copy.begin(),copy.end(),road.bytes.begin()));
    check(std::ranges::any_of(std::span(road.bytes).subspan(copy.size()),[](auto b){return b!=0;}));
    bool duplicate=false;
    try { neon::attach(road,root/"scramble-light.pack"); }
    catch(const std::runtime_error&) { duplicate=true; }
    check(duplicate);
    for(unsigned z=0;z<neon::nz;++z) {
        const auto pos=neon::address(neon::left+z,neon::top+neon::nx+neon::nx/2);
        for(unsigned k=0;k<3;++k) check(field.rgba16f[pos+k]>0);
    }
    std::cout<<seen.size()<<" L2 and gloss samples, "<<mirrors.size()<<" mirror pixels\n";
}
