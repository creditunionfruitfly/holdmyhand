#include "render/gi/flood.hpp"
#include <iostream>
#include <utility>
#include <glm/packing.hpp>
#include <stdexcept>

using namespace hmh::gi;
namespace fc = hmh::gi::flood;
void check(bool ok) {
    if (!ok) throw std::runtime_error("Flood Clock address conflict");
}

int main(int argc, char** argv) {
    check(argc==2);
    auto field=grid::load(argv[1]);
    auto test=fc::allocate();
    const auto original=field.rgba16f;

    // Neither a dirty packet nor a replacement bank may damage the
    // currently visible set. Alter an interior texel, away from margins.
    test.rgba16f.back()=0;
    bool rejected=false;
    try { fc::install(field,test); }
    catch(const std::runtime_error&) {rejected=true;}
    check(rejected && field.rgba16f==original);
    test=fc::allocate();
    const auto changed=fc::address(fc::gloss+1,fc::height-1);
    field.rgba16f[changed]^=1;
    rejected=false;
    try { fc::install(field,test); }
    catch(const std::runtime_error&) {rejected=true;}
    field.rgba16f[changed]^=1;
    check(rejected && field.rgba16f==original);

    // Give every virtual pixel a unique ordered pair, then emulate the
    // fragment shader's physical shadow read across both complete rows.
    for(unsigned y=0;y<fc::height;++y)
        for(unsigned x=0;x<fc::pitch;++x)
            fc::ibl::store(test,fc::packed(x,y),vec3(x,y,1));
    fc::install(field,test);
    for(unsigned y=0;y<grid::rows;++y) for(unsigned x=0;x<grid::columns;++x) {
        const bool alias=y<fc::height && (x<4*fc::nz ||
            (x>=fc::second && x<fc::second+4*fc::nz) ||
            (x>=fc::last && x<fc::last+fc::nz) ||
            (x>=fc::gloss && x<fc::gloss+fc::face*std::size(fc::levels)));
        const auto pixel=[&](unsigned col){
            auto tile=4*(y/grid::side)+col/grid::side;
            return fc::ibl::channel(grid::atlasSize,tile,1+col%grid::side,1+y%grid::side);
        };
        const auto a=&original[pixel(x)], b=&std::as_const(field).rgba16f[pixel(alias?fc::reference:x)];
        check(std::equal(a,a+4,b));
    }
    for (unsigned k=0;k<fc::bands;++k)
        for(unsigned y=0;y<fc::height;++y) for(unsigned z=0;z<fc::nz;++z) {
            const auto p=&test.rgba16f[fc::packed(k*fc::nz+z,y)];
            const auto q=&field.rgba16f[fc::address(fc::bandColumn(k)+z,y)];
            check(std::equal(p,p+4,q));
        }
    // The last row is extended to the end wall in the player. A
    // receiver on the open centreline sees the full upper hemisphere
    // within one metre. It must never sample the bottom of a joint.
    field.rgba16f=original;
    fc::load(field,std::filesystem::path(argv[1]).parent_path()/"temple-light.pack");
    const auto u=fc::gloss+fc::nz-1;
    const auto v=fc::face+fc::across/2;
    check(glm::unpackHalf2x16(field.rgba16f[fc::address(u,v)+2]).x==1.f);
    std::cout<<grid::columns*grid::rows*grid::channels<<" Paris depths unchanged\n";
}
