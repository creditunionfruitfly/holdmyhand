#include "render/gi/erg.hpp"
#include <iostream>
#include <stdexcept>

using namespace hmh::gi;
void check(bool ok) {
    if(!ok) throw std::runtime_error("Salt Road atlas collision");
}

int main(int argc,char** argv) {
    check(argc==2);
    const auto root=std::filesystem::path(argv[1]);
    auto field=grid::load(root/"paris-light.pack");
    flood::load(field,root/"temple-light.pack");
    const auto before=field.rgba16f;
    auto block=erg::allocate();
    const auto reject=[&]{
        try {erg::install(field,block);}
        catch(const std::runtime_error&){return true;}
        return false;
    };
    const auto alias=erg::address(5,0,0);
    field.rgba16f[alias]^=1;
    check(reject());
    field.rgba16f[alias]^=1;
    field.rgba16f[erg::glance(0,0)]=1;
    check(reject());
    field.rgba16f[erg::glance(0,0)]=0;
    block.rgba16f.back()=0;
    check(reject() && before==field.rgba16f);
    block=erg::allocate();

    for(unsigned i=0;i<erg::total;i++)
        erg::ibl::store(block,4*i,vec3(1+i%grid::side,1+i/grid::side,1));
    erg::install(field,block);
    std::vector<bool> used(before.size()/4);
    unsigned marked=0;
    erg::visit([&](auto from,auto to,auto){
        check(!used[to/4]);
        used[to/4]=true;
        const auto v=&block.rgba16f[from];
        check(std::equal(v,v+4,&field.rgba16f[to]));
        ++marked;
    });
    check(marked==erg::total);
    // Emulate the lookup of the previous stages including every
    // alias to the shadow plane. The divider keeps its original value.
    for(unsigned tile=0;tile<12;++tile) for(unsigned y=0;y<grid::side;++y)
        for(unsigned x=0;x<grid::side;++x) {
            auto i=erg::ibl::channel(grid::atlasSize,tile,1+x,1+y);
            auto original=&before[i];
            if(tile==2) {
                const auto column=tile*grid::side+x;
                const bool covered=y<2*erg::height &&
                    ((column>=erg::first && column<erg::first+2*erg::nz) ||
                     (column>=erg::second && column<erg::second+erg::nz));
                if(covered) i=flood::address(flood::reference,y);
            } else if(tile==10 && used[i/4]){
                check(x>=erg::left && y>=grid::belowL2);
                check(!original[0] && !original[1] && !original[2]);
                continue;
            }
            check(std::equal(original,original+4,&field.rgba16f[i]));
        }
    check(glm::length(erg::sky({0,1,0}))>0);
    field.rgba16f=before;
    erg::load(field,root/"sahara-light.pack");
    // The renderer sees binary32 values loaded from binary16. Exercise
    // the actual shift, exponent, modulus and margin addressing on all
    // six shadow lanes. Compare with both packets on disk.
    {
        relief::Map depth(relief::count);
        std::ifstream file(root/"sahara-light.pack",std::ios::binary);
        file.seekg(sizeof(erg::Header)+erg::total*8).read(reinterpret_cast<char*>(depth.data()),
                                                       std::streamsize(depth.size()*2));
        check(bool(file));
        unsigned high=0,low=0;
        for(unsigned index=0;index<relief::count;++index) {
            unsigned value=0;
            for(unsigned side=0;side<2;side++) {
                const auto x=(index%relief::block)*2+side;
                const auto y=erg::row0+(index/relief::block%erg::folds)*relief::across+index/relief::along;
                const auto offset=4*((x+2*(x/grid::side)+1)+field.width*(y+2*(y/grid::side)+1));
                check(offset==relief::address(index/relief::along,index%relief::along,side));
                for(unsigned lane=0;lane<3;lane++) {
                    const auto at=offset+lane;
                    const float fetched=glm::unpackHalf2x16(field.rgba16f[at]).x;
                    const unsigned word=(std::bit_cast<unsigned>(fetched)>>13)-((127-15+1)<<10);
                    const auto back=word%erg::digits+erg::origin;
                    check(back==before[at]);
                    value|=(word/erg::digits)<<(6*side+2*lane);
                }
            }
            check(value==depth[index]);
            const auto height=erg::loY+relief::quantum*value;
            high+=height>erg::capture.y;
            low+=height<0;
        }
        check(high && low);
        auto staged=field.rgba16f;
        depth.back()=relief::levels+1;
        field.rgba16f=before;
        bool failed=false;
        try {relief::install(field,depth);}
        catch(const std::runtime_error&) {failed=true;}
        check(failed && field.rgba16f==before);
        field.rgba16f=std::move(staged);
        std::cout<<depth.size()<<" desert heights and "<<6*depth.size()<<" earlier channels verified\n";
    }
    // At least one sky direction stays open over each centre-line eye.
    for(unsigned z=0;z<erg::nz;++z) {
        auto i=erg::address(0,z,erg::nx+erg::nx/2);
        for(unsigned k=0;k<3;++k) check(field.rgba16f[i+k]>0);
    }
    std::cout<<marked<<" unique RGB texels, all earlier lookups intact\n";
}
