#include "set.hpp"
#include "render/gi/day.hpp"
#include <engine/materials/probes.hpp>
#include <engine/assets/pack.hpp>
#include <future>
#include <iostream>
#include <thread>

using namespace hmh::gi;
namespace r = engine::render;
namespace fc = hmh::gi::flood;

namespace {
void row(fc::Environment& out, const Tracer& tracer, unsigned z) {
    for (unsigned y=0;y<fc::ny;++y) for (unsigned x=0;x<fc::nx;++x) {
        const auto p=project(tracer.trace(fc::position(x,y,z)));
        for (unsigned k=0;k<p.size();++k) {
            auto value=p[k]+(k==0?0.f:fc::bias);
            if (!glm::all(glm::greaterThanEqual(value,vec3(0))) ||
                !glm::all(glm::lessThan(value,vec3(65504))))
                throw std::runtime_error("Cannot encode probe at row "+std::to_string(z)+
                    " band "+std::to_string(k)+" min "+std::to_string(std::min({value.x,value.y,value.z})));
            fc::ibl::store(out,fc::packed(k*fc::nz+z,y*fc::nx+x),value);
        }
    }
    // Three overlapping longitudinal strips, a metre of local visibility
    // above the causeway. The probe itself carries longer paths.
    for (unsigned i=0;i<fc::across;++i) {
        vec3 sum{};
        const float x=((i+.5f)/fc::across-.5f)*grid::settsWidth;
        for (unsigned c=0;c<3;++c) {
            const float metres=fc::start.z+(z+c*(fc::nz-1))*fc::steps.z/3;
            const vec3 up{0,1,0}, origin{x,fc::start.y,-metres};
            const auto& b=tracer.surfaces();
            auto ground=b.intersect(origin,-up,fc::steps.y);
            if (!ground) { sum[c]=1; continue; }
            // The sheet applies to the causeway. Joints are narrower
            // than a receiver. A ray through one can hit the subgrade.
            // Keep that sample on the walking plane, including the last
            // row, which supplies all paving beyond the finish mark.
            auto p=origin+up*(transport::offset-std::min(ground.t,origin.y));
            float open=0, total=0;
            for (auto d : directions()) if (d.y>0) {
                auto hit=b.intersect(p,d,fc::steps.y);
                total+=d.y;
                open+=d.y*(hit ? glm::smoothstep(0.f,fc::steps.y,hit.t) : 1.f);
            }
            sum[c]=open/total;
        }
        fc::ibl::store(out,fc::packed(fc::bands*fc::nz+z,fc::face+i),sum);
    }
}

} // namespace

int main(int argc,char** argv) try {
    if (argc!=6) throw std::runtime_error("Expected Paris, temple, base lighting, output and jobs");
    auto jobs=unsigned(std::stoul(argv[5]));
    if (!jobs || jobs>std::max(1u,std::thread::hardware_concurrency()))
        throw std::invalid_argument("Invalid worker count");
    auto base=grid::load(argv[3]);
    auto sun=engine::assets::loadScene(argv[1],{.validateSurface=true});
    const auto sky=std::ranges::find(sun.textures,"Sky radiance",&r::Texture::name);
    if (sky==sun.textures.end()) throw std::runtime_error("Missing sky");
    auto stage=engine::assets::loadScene(argv[2],{.validateSurface=true});
    stage.updateWorld();
    const Tracer tracer(bake::geometry(stage,fc::paint),Hemisphere(*sky).split());
    stage={};
    sun={};
    std::cout<<tracer.surfaces().triangles().size()<<" static triangles, "
             <<fc::height*fc::nz<<" probes, "<<fc::height*fc::nz*transport::paths<<" paths"<<std::endl;
    auto block=fc::allocate();
    std::vector<std::future<void>> tasks;
    for (unsigned i=0;i<jobs;++i)
        tasks.emplace_back(std::async(std::launch::async,[&,i]{
            for (unsigned z=i;z<fc::nz;z+=jobs) row(block,tracer,z);
        }));
    for(auto& task:tasks) task.get();
    bake::specular(tracer,fc::capture,[&](unsigned k,unsigned x,unsigned y,const auto* p){
        const auto dst=fc::packed(fc::bands*fc::nz+fc::face*k+x,y);
        std::copy_n(p,4,block.rgba16f.data()+dst);
    });
    fc::install(base,block);
    fc::save(block,argv[4]);
    std::cout<<"Verified every aliased sun sample and saved "<<argv[4]<<std::endl;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
