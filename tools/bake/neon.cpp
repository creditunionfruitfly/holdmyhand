#include "set.hpp"
#include "windows.hpp"
#include "render/gi/erg.hpp"
#include "render/gi/neon.hpp"
#include <engine/assets/pack.hpp>
#include <future>
#include <iostream>
#include <thread>

using namespace hmh::gi;

namespace {
bool moving(std::string_view id) {
    for(auto prefix:{"Gate-","Train-","March-","Foot-","Bell-","Spine-","Fin-","Fluke-","Chime-","Barbel-"})
        if(id.starts_with(prefix)) return true;
    return false;
}

// Reflect the fixed eye in the street. Start beyond the painted plane
// and store axial range with radiance so a leaning eye can reproject it.
void puddle(neon::Environment& road,const Tracer& tracer,unsigned station) {
    using namespace neon;
    const vec3 eye(0,-capture.y,-(zero+stride*station));
    for(unsigned y=0;y<rows;++y) for(unsigned x=0;x<cols;++x) {
        vec3 light(0);
        float nearest=depth;
        for(unsigned j=0;j<taps;++j) for(unsigned i=0;i<taps;++i) {
            const float u=(x+(i+.5f)/taps)/cols, v=(y+(j+.5f)/taps)/rows;
            const vec3 ray=glm::normalize(vec3((2*u-1)*slope,v*slope,-1));
            const auto pos=eye+ray*((start.y-eye.y)/ray.y);
            const auto hit=tracer.surfaces().intersect(pos,ray);
            if(hit) nearest=std::min(nearest,eye.z-pos.z-ray.z*hit.t);
            const auto sample=((x+cols*y)*taps*taps+j*taps+i)%transport::paths;
            light+=tracer.radiance(pos,ray,sample,1);
        }
        const auto index=reflected(station,x,y);
        ibl::store(road,index,light/float(taps*taps));
        road.rgba16f[index+3]=std::uint16_t(glm::packHalf2x16({nearest,1}));
    }
}
} // namespace

int main(int argc,char** argv) try {
    if(argc!=7) throw std::invalid_argument("Expected district, day, dial, desert, output, jobs");
    const auto workers=unsigned(std::stoul(argv[6]));
    if(!workers || workers>std::max(1u,std::thread::hardware_concurrency()))
        throw std::invalid_argument("Invalid worker count");
    auto stage=engine::assets::loadScene(argv[1],{.validateSurface=true});
    stage.updateWorld();
    auto instances=stage.draws;
    std::erase_if(stage.draws,[&](const auto& d){return moving(stage.nodes[d.node].name);});
    auto tris=bake::geometry(stage,neon::paint,true);
    stage.draws=std::move(instances);
    windows::reflectors(tris);
    const Tracer tracer(std::move(tris),Lighting{neon::sun,neon::direct,neon::sky});
    const auto surfaces=windows::counters(stage,tracer,workers);
    stage={};
    auto field=grid::load(argv[2]);
    flood::load(field,argv[3]);
    erg::load(field,argv[4]);
    auto block=neon::allocate(), road=neon::eyes();
    std::cout<<tracer.surfaces().triangles().size()<<" static triangles, "
             <<neon::band*transport::paths<<" probe paths, "
             <<neon::width*neon::lines*neon::taps*neon::taps<<" reflection paths"<<std::endl;
    std::vector<std::future<void>> tasks;
    for(unsigned worker=0;worker<workers;worker++)
        tasks.emplace_back(std::async(std::launch::async,[&,worker]{
            for(unsigned z=worker;z<neon::nz;z+=workers)
                for(unsigned y=0;y<neon::ny;y++) for(unsigned x=0;x<neon::nx;x++) {
                    const auto sample=project(tracer.trace(neon::position(x,y,z)));
                    for(unsigned k=0;k<sample.size();k++){
                        const auto value=sample[k]+(k==0?0.f:neon::bias);
                        if(!glm::all(glm::greaterThanEqual(value,vec3(0))) ||
                           !glm::all(glm::lessThan(value,vec3(65504))))
                            throw std::runtime_error("City band out of range at "+std::to_string(z));
                        neon::ibl::store(block,neon::at(k,z,x+neon::nx*y),value);
                    }
                }
            for(unsigned i=worker;i<neon::tiles;i+=workers) puddle(road,tracer,i);
        }));
    for(auto& t:tasks) t.get();
    bake::specular(tracer,neon::capture,[&](unsigned k,unsigned x,unsigned y,const auto* p){
        std::copy_n(p,4,block.rgba16f.data()+neon::glossyAt(k,x,y));
    });
    neon::install(field,block);
    neon::save(block,road,surfaces,argv[5]);
    std::cout<<"Verified three earlier fields and saved "<<argv[5]<<std::endl;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
