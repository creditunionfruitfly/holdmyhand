#include "render/gi/flood.hpp"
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
Tracer scene(const r::Scene& clock, const r::Texture& sky) {
    std::vector<Triangle> triangles;
    for (const auto& d : clock.draws) {
        const auto& node=clock.nodes[d.node];
        if (node.name.starts_with("Gate-") || node.name.starts_with("Orbit-") ||
            node.name.starts_with("Regulator-")) continue;
        const auto& mat=clock.materials[d.material];
        vec3 paint=mat.base;
        if (mat.albedo>=0) {
            const auto& name=clock.textures.at(mat.albedo).name;
            const auto m=std::ranges::find(fc::paint,name,&fc::Return::name);
            if (m==std::end(fc::paint)) throw std::runtime_error("Missing tile mean for "+name);
            paint*=m->colour;
        }
        const auto world=[&](const r::Vertex& v){return vec3(node.world*glm::vec4(v.position,1));};
        for (unsigned off=d.firstIndex;off<d.firstIndex+d.indexCount;off+=3) {
            const auto& a=clock.vertices[clock.indices[off]];
            const auto& b=clock.vertices[clock.indices[off+1]];
            const auto& c=clock.vertices[clock.indices[off+2]];
            const auto rho=paint*vec3(a.color+b.color+c.color)/3.f;
            triangles.push_back({world(a),world(b),world(c),rho,mat.emissive});
        }
    }
    return Tracer(std::move(triangles),Hemisphere(sky).split());
}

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

void specular(fc::Environment& out, const Tracer& tracer) {
    const vec3 eye(fc::capture.x,fc::capture.y,-fc::capture.z);
    unsigned j=0;
    auto cube=engine::materials::captureEnvironment(eye,[&](vec3 p,vec3 d) {
        return tracer.radiance(p,d,j++%transport::paths);
    },grid::reflectionSize,grid::reflectionSize/2,fc::side,transport::paths);
    for (unsigned k=0;k<std::size(fc::levels);++k)
        for (unsigned y=0;y<fc::face;++y)
            for (unsigned x=0;x<fc::face;++x) {
                auto src=fc::ibl::channel(fc::side,fc::levels[k],1+x,1+y);
                auto dst=fc::packed(fc::bands*fc::nz+fc::face*k+x,y);
                std::copy_n(cube.rgba16f.data()+src,4,out.rgba16f.data()+dst);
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
    const auto tracer=scene(stage,*sky);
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
    specular(block,tracer);
    fc::install(base,block);
    fc::save(block,argv[4]);
    std::cout<<"Verified every aliased sun sample and saved "<<argv[4]<<std::endl;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
