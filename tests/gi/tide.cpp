#include "config.hpp"
#include "render/gi/erg.hpp"
#include "render/gi/coastal.hpp"
#include "render/gi/squall.hpp"
#include "render/gi/smoke.hpp"
#include <engine/assets/pack.hpp>
#include <iostream>
#include <source_location>

using namespace hmh::gi;
void check(bool ok, const std::source_location& where=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Riptide Radio light check at line "+std::to_string(where.line()));
}

int main(int argc,char** argv) {
    check(argc==2);
    const auto root=std::filesystem::path(argv[1]);
    {
        tide::Plane sky(squall::size);
        check(sky.size()==squall::width*squall::rows*4);
        auto h=squall::header(sky);
        check(h[1]==squall::width && h[2]==squall::rows);
        sky.back()=255;
        check(h!=squall::header(sky));
        bool rejected=false;
        try {squall::load(root/"miami-light.pack");}
        catch(const std::runtime_error&){rejected=true;}
        check(rejected);
    }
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
    auto plane=tide::load(field,root/"miami-light.pack");
    check(plane.solar.size()==4*tide::area);
    check(plane.reflections.size()==tide::bytesPerMirrorSheet);
    auto signature=tide::header(block,plane);
    plane.reflections.front()^=1;
    check(signature!=tide::header(block,plane));
    plane.reflections.front()^=1;
    for(unsigned z=0;z<tide::nz;z++) {
        const auto centre=tide::address(0,z,tide::nx+tide::nx/2);
        for(unsigned k=0;k<3;k++) check(field.rgba16f[centre+k]>0);
    }
    const auto sheet=squall::load(root/"miami-sky.pack");
    {
        // Both hemispheres must be bound and independently addressable
        // on a single dome during the handoff.
        bool rejected=false;
        try { smoke::load(root/"miami-sky.pack"); }
        catch(const std::runtime_error&) { rejected=true; }
        check(rejected);
        engine::render::Scene sky;
        sky.materials.push_back({.name="Heavens"});
        sky.materials.push_back({.name="Tide Sea"});
        squall::bind(sky,sheet);
        auto smokeSheet=sheet;
        std::ranges::fill(smokeSheet.bytes,128);
        const auto decoded=smoke::sample(smokeSheet,vec3(0,0,-1));
        const auto half=128.f/255;
        check(decoded==vec3(half*half*smoke::gain));
        check(smoke::sample(smokeSheet,vec3(0,-1,0))==smoke::wet);
        smoke::bind(sky,std::move(smokeSheet));
        check(sky.materials[0].orm==0 && sky.materials[0].normal==1 &&
              sky.materials[1].orm==0 && sky.materials[1].normal<0);
    }
    const auto highNoon=squall::sample(sheet,vec3(0,1,0));
    check(highNoon.z>highNoon.y && highNoon.y>highNoon.x);
    check(squall::sample(sheet,vec3(0,-1,0))==squall::wet);
    check(squall::sample(sheet,vec3(0.f,0,1))==squall::sample(sheet,vec3(-0.f,0,1)));
    auto kit=engine::assets::loadScene(root/"miami.pack",{.validateSurface=true});
    const auto slot=tide::bind(kit,std::move(plane));
    const auto& map=kit.textures.at(slot);
    check(map.width==tide::across && map.height==tide::along && map.levels==1);
    const auto& portraits=kit.textures.at(slot+1);
    check(portraits.width==tide::mirrorWidth && portraits.height==tide::mirrorHeight);
    for(auto& m:kit.materials) {
        check((m.orm==int(slot))==tide::receiver(m.name) && m.roughness>0);
        check((m.albedo==int(slot+1))==(m.name=="Tide Sea"));
    }
    check(tide::phase(hmh::miami::start)==0 && tide::phase(hmh::miami::end)==1);
    check(glm::length(tide::key(hmh::miami::end)-glm::normalize(tide::sun))<hmh::config::floorLimit);
    float high=0,low=1;
    for(double d=hmh::miami::end;d<hmh::miami::last;d+=hmh::config::takeSpeed/hmh::config::hz) {
        const auto pose=vec3(0,tide::capture.y,-float(d));
        const auto access=tide::blocked(map.bytes,pose);
        high=std::max(access,high);
        low=std::min(access,low);
        const auto value=tide::shade(map.bytes,vec3(0),d);
        check(value==float(unsigned(value)) && (unsigned(value)>>16)==unsigned(access*255+.5f));
    }
    check(high>low && low==0);
    auto copy=map.bytes;
    std::ranges::fill(copy,255);
    check(tide::shade(copy,vec3(0),hmh::miami::end)==float(0xffffff));
    check(tide::shade(copy,vec3(0),hmh::miami::start-1)==0);
    std::cout<<"Palm shade "<<low<<" to "<<high<<"\n";
    engine::materials::validateEnvironment(field);
    std::cout<<seen.size()<<" beach radiances in an undisturbed four-stage field\n";
}
