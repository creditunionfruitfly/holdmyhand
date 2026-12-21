#include "mirrors.hpp"
#include "solar.hpp"
#include "render/gi/tide.hpp"
#include "render/gi/squall.hpp"
#include "miami-config.hpp"
#include <engine/assets/pack.hpp>
#include <future>
#include <iostream>
#include <numbers>
#include <thread>

using namespace hmh::gi;

using namespace hmh::gi::tide;

int main(int argc,char** argv) try {
    if(argc!=6) throw std::invalid_argument("Expected beach, daylight, output, jobs, sky");
    const auto workers=unsigned(std::stoul(argv[4]));
    if(!workers || workers>std::max(1u,std::thread::hardware_concurrency()))
        throw std::invalid_argument("Invalid worker count");
    auto stage=engine::assets::loadScene(argv[1],{.validateSurface=true});
    stage.updateWorld();
    const auto clouds=squall::load(argv[5]);
    auto atlantic=[&](vec3 ray){return squall::sample(clouds,ray);};
    const Lighting daylight{sun,direct,atlantic};
    Layers layers{Plane(area*4),tide::reflect(stage,daylight,workers)};
    std::cout<<mirrorRows*mirrorViews<<" water views, "
             <<bytesPerMirrorSheet/4*sub*sub<<" primary rays"<<std::endl;
    std::erase_if(stage.draws,[&](const auto& d){
        const auto& id=stage.nodes[d.node].name;
        return id.starts_with("Boat-") || id.starts_with("Spray-") || id.starts_with("Flag-");
    });
    const Tracer tracer(bake::geometry(stage,paint,true),daylight);
    stage={};
    auto field=grid::load(argv[2]);
    auto block=allocate();
    const bake::Solar<samples,contact,across,sub> rays(sun,height,spread,sx,left,back,reach);

    std::cout<<tracer.surfaces().triangles().size()<<" static triangles, "
             <<band*transport::paths<<" probe paths, "<<area*(samples+contact+1)<<" ground rays"<<std::endl;
    std::vector<std::future<void>> tasks;
    for(unsigned worker=0;worker<workers;++worker)
        tasks.emplace_back(std::async(std::launch::async,[&,worker]{
            for(unsigned z=worker;z<nz;z+=workers) {
                for(unsigned y=0;y<ny;y++) for(unsigned x=0;x<nx;x++) {
                    const auto values=project(tracer.trace(position(x,y,z)));
                    for(unsigned k=0;k<values.size();k++) {
                        const auto value=values[k]+(k==0 ? 0.f : bias);
                        if(!glm::all(glm::greaterThanEqual(value,vec3(0))) ||
                           !glm::all(glm::lessThan(value,vec3(65504))))
                            throw std::runtime_error("Beach band out of range at "+std::to_string(z));
                        ibl::store(block,at(k,z,x+y*nx),value);
                    }
                }
            }
            for(unsigned j=worker;j<along;j+=workers) rays.row(layers.solar,tracer.surfaces(),j,
                [](float x){return x < -bank ? float(hmh::miami::kerb) : 0.f;});
        }));
    for(auto& t:tasks) t.get();
    bake::specular(tracer,capture,[&](unsigned k,unsigned x,unsigned y,const auto* p){
        std::copy_n(p,4,block.rgba16f.data()+reflection(k,x,y));
    });
    install(field,block);
    save(block,layers,argv[3]);
    std::cout<<"Verified daylight guards and wrote "<<argv[3]<<std::endl;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
