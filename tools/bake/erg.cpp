#include "set.hpp"
#include "render/gi/erg.hpp"
#include <engine/assets/pack.hpp>
#include <future>
#include <iostream>
#include <thread>

using namespace hmh::gi;

int main(int argc,char** argv) try {
    if(argc!=6) throw std::invalid_argument("Expected stage, base, dial, output, jobs");
    const auto workers=unsigned(std::stoul(argv[5]));
    if(!workers || workers>std::max(1u,std::thread::hardware_concurrency()))
        throw std::invalid_argument("Invalid worker count");
    auto stage=engine::assets::loadScene(argv[1],{.validateSurface=true});
    stage.updateWorld();
    const Tracer tracer(bake::geometry(stage,erg::paint),Lighting{erg::sun,erg::direct,erg::sky});
    stage={};
    auto field=grid::load(argv[2]);
    flood::load(field,argv[3]);
    auto block=erg::allocate();
    relief::Map depth(relief::count);

    std::cout<<tracer.surfaces().triangles().size()<<" static triangles, "
             <<erg::height*erg::nz<<" probes, "<<erg::height*erg::nz*transport::paths
             <<" paths"<<std::endl;
    std::vector<std::future<void>> tasks;
    for(unsigned worker=0;worker<workers;worker++)
        tasks.emplace_back(std::async(std::launch::async,[&,worker]{
            for(unsigned i=worker;i<relief::across;i+=workers)
                relief::trace(depth,tracer.surfaces(),i);
            for(unsigned z=worker;z<erg::nz;z+=workers)
                for(unsigned y=0;y<erg::ny;y++) for(unsigned x=0;x<erg::nx;x++) {
                    const auto sample=project(tracer.trace(erg::position(x,y,z)));
                    for(unsigned k=0;k<sample.size();k++){
                        const auto value=sample[k]+(k==0?0.f:erg::bias);
                        if(!glm::all(glm::greaterThanEqual(value,vec3(0))) ||
                           !glm::all(glm::lessThan(value,vec3(65504))))
                            throw std::runtime_error("Salt Road band out of range at "+std::to_string(z));
                        erg::ibl::store(block,erg::at(k,z,x+erg::nx*y),value);
                    }
                }
        }));
    for(auto& task:tasks) task.get();
    bake::specular(tracer,erg::capture,[&](unsigned k,unsigned x,unsigned y,const auto* p){
        std::copy_n(p,4,block.rgba16f.data()+erg::glossyAt(k,x,y));
    });
    erg::install(field,block);
    relief::install(field,depth);
    erg::save(block,depth,argv[4]);
    std::cout<<"Verified the earlier lookups and saved "<<argv[4]<<std::endl;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
