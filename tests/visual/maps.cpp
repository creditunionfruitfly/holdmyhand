#include "platform/web/maps.hpp"
#include <iostream>
#include <source_location>

namespace {
using namespace hmh::web;
using namespace r;
void check(bool value,std::source_location at=std::source_location::current()) {
    if(!value) throw std::runtime_error("Mobile texture at "+std::to_string(at.line()));
}

// A BC7 mode 6 block with equal end points and a zero selector field.
// Exercise distinct RGBA bytes and both endpoint parity bits.
void block(Texture& t,unsigned c) {
    std::uint64_t word=1u<<6;
    for(unsigned i=0;i<4;++i) {
        const auto value=std::uint64_t(c+2*i)>>1;
        word|=(value|(value<<7))<<(7+i*14);
    }
    word|=std::uint64_t(c&1)<<63;
    for(unsigned i=0;i<8;++i) t.bytes.push_back(std::uint8_t(word>>(8*i)));
    t.bytes.push_back(c&1);
    t.bytes.insert(t.bytes.end(),7,0);
}
void texel(const Texture& t,std::size_t at,unsigned red) {
    for(unsigned i=0;i<4;++i) check(t.bytes.at(at*4+i)==red+2*i);
}
}
int main() {
    Scene scene;
    for(auto f:{Format::bc7srgb,Format::bc7}) {
        Texture t{"Bank",16,8,5,f,{}};
        for(unsigned k=0;k<13;++k) block(t,k);
        auto shortMap=t;
        shortMap.bytes.pop_back();
        bool refused=false;
        try { expand(shortMap); } catch(const std::invalid_argument&) {refused=true;}
        check(refused);
        scene.textures.push_back(t);
    }
    Texture single{"Leaf",4,4,1,Format::bc7,{}};
    block(single,243);
    scene.textures.push_back(single);
    check(&unpackMaps(scene)==&scene);
    for(const auto& t:scene.textures) r::map_detail::charge(t);
    for(unsigned i=0;i<2;++i) {
        auto& t=scene.textures[i];
        check(t.width==8 && t.height==4 && t.levels==4 && t.bytes.size()==43*4);
        check(t.format==(i==0 ? Format::srgb8 : Format::rgba8));
        for(unsigned k=0;k<32;++k) texel(t,k,8+(k%8)/4);
        for(unsigned k=32;k<40;++k) texel(t,k,10);
        texel(t,40,11); texel(t,41,11); texel(t,42,12);
        check(!expand(t));
    }
    texel(scene.textures.back(),15,243);
    std::cout<<"Both colour spaces, partial rows, final mips and one-level textures passed\n";
}
