#include "render/gi/ice.hpp"
#include "render/gi/smoke.hpp"
#include <engine/assets/pack.hpp>
#include <iostream>
#include <source_location>
using namespace hmh::gi;
namespace {
void check(bool ok,const std::source_location& at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Blue Passage light at "+std::to_string(at.line()));
}
}

int main(int argc,char** argv) {
    check(argc==2);
    const std::filesystem::path dir(argv[1]);
    auto light=grid::load(dir/"paris-light.pack");
    flood::load(light,dir/"temple-light.pack");
    erg::load(light,dir/"sahara-light.pack");
    neon::load(light,dir/"tokyo-light.pack");
    tide::load(light,dir/"miami-light.pack");
    ember::load(light,dir/"australia-light.pack");
    night::load(light,dir/"neva-light.pack");
    const auto original=light.rgba16f;
    frost::Words test(frost::words);
    const auto reject=[&]{
        try { frost::install(light,test); }
        catch(const std::runtime_error&) {return true;}
        return false;
    };
    test.back()=0x7c00;
    check(reject() && original==light.rgba16f);
    test.back()=0;
    test[frost::lanes*frost::band-1]=0x3c01;
    check(reject() && original==light.rgba16f);
    test[frost::lanes*frost::band-1]=0;
    std::vector<bool> changed(original.size()),visited(frost::words);
    std::size_t edge{};
    frost::visit([&](unsigned from,auto to){
        check(!visited.at(from) && !changed.at(to));
        check(to%4==1 || to%4==2);
        changed[to]=true;
        visited[from]=true;
        edge=to;
    });
    check(std::ranges::find(visited,false)==visited.end());
    light.rgba16f[edge]^=1;
    check(reject());
    light.rgba16f[edge]^=1;
    check(light.rgba16f==original);
    auto stage=engine::assets::loadScene(dir/"polar.pack",{.validateSurface=true});
    auto sheets=frost::load(light,dir/"polar-light.pack",stage.vertices.size());
    engine::materials::validateEnvironment(light);
    // Every older sample, including red in the Paris arch area, stays
    // exactly the same even after the renderer validates the borders.
    for(std::size_t i=0;i<original.size();++i)
        if(!changed[i]) check(original[i]==light.rgba16f[i]);
    const auto index=[](double s){return unsigned((s-frost::from)/frost::steps.z);};
    const auto mean=[&](double s){
        return frost::ambient(light,frost::nx/2,frost::ny/2,index(s));
    };
    const auto open=mean(frost::capture.z),blue=mean(frost::inside.z);
    check(glm::length(open)>glm::length(blue) && blue.b>blue.r);
    for(unsigned i=1;i<frost::views;++i)
        check(frost::stationAt(i)>frost::stationAt(i-1));
    check(frost::stationAt(0)==hmh::polar::start-hmh::config::chunkMetres);
    check(frost::stationAt(frost::views-1)==hmh::polar::last+hmh::config::chunkMetres);
    check(frost::shade(0,sheets.access,vec3(0),frost::from)==0);
    check(frost::shade(0,sheets.access,vec3(0),frost::inside.z)>0);
    const auto key=frost::key(hmh::polar::last);
    check(glm::distance(glm::mat3(glm::inverse(hmh::world::ShelfFrame(hmh::polar::last).view()))*key,
                        glm::normalize(frost::sun))<hmh::polar::joint);
    stage.materials.emplace_back().name="Heavens";
    smoke::bind(stage,smoke::load(dir/"australia-sky.pack"));
    pearl::bind(stage,pearl::load(dir/"neva-sky.pack"));
    const auto& sky=stage.textures.back();
    const auto old=sky.bytes;
    cirrus::bind(stage,cirrus::load(dir/"polar-sky.pack"));
    check(std::equal(old.begin(),old.end(),sky.bytes.begin()));
    const auto id=frost::bind(stage,stage.vertices,std::move(sheets));
    check(stage.textures.at(id).height==frost::along+frost::lining);
    const auto& rays=stage.textures.at(id).bytes;
    unsigned wall=0,skyRay=0;
    for(auto i=frost::across*frost::along*4;i<rays.size();i+=4) {
        wall+=rays[i+3]<255/2;
        skyRay+=rays[i+3]==255;
    }
    check(wall>0 && skyRay>0 && wall>skyRay);
    check(stage.textures.at(id+1).height==frost::lines*frost::views);
    std::cout<<"All bridge coverage words preserved. Chamber L0 "
             <<blue.x<<", "<<blue.y<<", "<<blue.z<<" vs outside "
             <<open.x<<", "<<open.y<<", "<<open.z<<"\n";
}
