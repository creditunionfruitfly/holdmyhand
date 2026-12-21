#include "render/gi/erg.hpp"
#include "render/gi/tide.hpp"
#include <iostream>

using namespace hmh::gi;
void check(bool ok) {
    if(!ok) throw std::runtime_error("Riptide Radio atlas collision");
}

int main(int argc,char** argv) {
    check(argc==2);
    const auto root=std::filesystem::path(argv[1]);
    auto field=grid::load(root/"paris-light.pack");
    flood::load(field,root/"temple-light.pack");
    erg::load(field,root/"sahara-light.pack");
    neon::load(field,root/"tokyo-light.pack");
    const auto before=field.rgba16f;
    auto block=tide::allocate();
    const auto reject=[&]{
        try {tide::install(field,block);}
        catch(const std::runtime_error&){return true;}
        return false;
    };
    const auto guard=neon::address(tide::Ax-2,tide::Ay-2);
    field.rgba16f[guard]=1;
    check(reject());
    field.rgba16f[guard]=0;
    block.rgba16f.back()=0;
    check(reject() && field.rgba16f==before);
    for(unsigned i=0;i<tide::total;i++)
        tide::ibl::store(block,4*i,vec3(1+i%grid::side,1+i/grid::side,1));
    tide::install(field,block);

    std::vector<bool> used(before.size()/4), seen(tide::total);
    tide::visit([&](auto src,auto dst){
        check(!used.at(dst/4) && !seen.at(src/4));
        seen[src/4]=used[dst/4]=true;
        const auto v=&block.rgba16f[src];
        check(std::equal(v,v+4,&field.rgba16f[dst]));
    });
    for(unsigned tile=0;tile<12;++tile) for(unsigned y=0;y<grid::side;++y)
        for(unsigned x=0;x<grid::side;++x) {
            const auto i=tide::ibl::channel(grid::atlasSize,tile,x+1,y+1);
            if(used[i/4]){
                check(tile==9 && (x<neon::left || y<neon::top));
                check(!before[i] && !before[i+1] && !before[i+2]);
            } else check(std::equal(&before[i],&before[i]+4,&field.rgba16f[i]));
        }
    check(std::ranges::find(seen,false)==seen.end());
    field.rgba16f=before;
    const auto plane=tide::load(field,root/"miami-light.pack");
    check(plane.size()==4*tide::area);
    for(unsigned z=0;z<tide::nz;z++) {
        const auto centre=tide::address(0,z,tide::nx+tide::nx/2);
        for(unsigned k=0;k<3;k++) check(field.rgba16f[centre+k]>0);
    }
    engine::materials::validateEnvironment(field);
    std::cout<<seen.size()<<" beach radiances in an undisturbed four-stage field\n";
}
