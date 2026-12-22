#include "render/gi/orbital.hpp"
#include "flight-config.hpp"
#include <engine/assets/pack.hpp>
#include <iostream>
#include <source_location>
#include <stdexcept>

using namespace hmh;
namespace {
void check(bool good,std::source_location src=std::source_location::current()) {
    if(!good) throw std::runtime_error("Station light at "+std::to_string(src.line()));
}
}

int main(int argc,char** argv) {
    check(argc==2);
    using namespace gi::orbital;
    const auto dir=std::filesystem::path(argv[1]);
    auto world=engine::assets::loadScene(dir/"flight.pack",{.validateSurface=true});
    const auto count=world.vertices.size();
    auto light=read(dir/"flight-light.pack",count);
    const auto h=light.header();
    check(h[4]==count && h[5]!=h[6]);
    auto old=light.surface[0];
    light.surface[0]^=1;
    check(h[5]!=light.header()[5]);
    light.surface[0]=old;
    bool rejected=false;
    try { (void)read(dir/"flight-light.pack",count-1); }
    catch(const std::runtime_error&) { rejected=true; }
    check(rejected);
    const auto before=world.vertices;
    auto grip=gi::orbital::bind(world.vertices,std::move(light));
    std::size_t shadow{},lightReturn{};
    for(std::size_t i=0;i<count;++i) {
        const auto& v=world.vertices[i];
        check(std::isfinite(v.tangent.w) && std::abs(v.tangent.w)>=1 && std::abs(v.tangent.w)<=gain+1);
        check(std::signbit(before[i].tangent.w)==std::signbit(v.tangent.w));
        check(v.color.a>=0 && v.color.a<=1);
        check(before[i].position==v.position && before[i].normal==v.normal);
        if(v.color.a<1) ++shadow;
        if(std::abs(v.tangent.w)>1) ++lightReturn;
    }
    check(shadow && shadow<count && lightReturn);
    check(grip.size()==laneBytes && from==flight::dock && from+pitch*rows==flight::clouds);
    check(shade(grip,vec3(0),flight::start)==0 && shade(grip,vec3(0),flight::clouds)==0);
    unsigned dark=0,lit=0;
    for(unsigned j=0;j<rows;++j) for(unsigned i=0;i<columns;++i) {
        const auto x=pitch*(i+.5f)-span/2;
        const auto m=double(from)+double(pitch)*(j+.5);
        const auto code=unsigned(shade(grip,vec3(x,0,0),m));
        for(unsigned k=0;k<levels;++k) {
            const auto value=grip[(j*columns+i)*levels+k];
            const auto given=(code>>(k*8))&255;
            check(std::abs(int(given)-value)<=1);
            dark+=value==255;
            lit+=value==0;
        }
    }
    check(dark && lit && dark+lit<laneBytes);
    std::cout<<lightReturn<<" vertex returns, "<<shadow<<" shadowed, "
             <<laneBytes-lit-dark<<" partial light samples\n";
}
