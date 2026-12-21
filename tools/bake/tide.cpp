#include "mirrors.hpp"
#include "render/gi/tide.hpp"
#include "render/gi/squall.hpp"
#include "miami-config.hpp"
#include <engine/assets/pack.hpp>
#include <future>
#include <iostream>
#include <numbers>
#include <thread>

using namespace hmh::gi;

namespace {
using namespace tide;

// The ground keeps area sunlight and cosine-weighted local access. For
// raised receivers store the topmost blocker on the oblique light ray.
// These values are independent of camera, pose, seed and frame duration.
struct Solar {
    vec3 l=glm::normalize(sun);
    vec3 top=l*(height/l.y);
    std::array<vec3,samples> disc;
    std::array<vec3,contact> ambient;
    Solar() {
        const vec3 t=glm::normalize(glm::cross(l,vec3(0,1,0)));
        const vec3 v=glm::cross(l,t);
        auto spiral=[](unsigned i) {
            return float(i)*std::numbers::pi_v<float>*(3-std::sqrt(5.f));
        };
        for(unsigned i=0;i<samples;i++) {
            const float angle=spiral(i);
            const float radius=std::sqrt((i+.5f)/samples)*spread;
            disc[i]=glm::normalize(l+radius*(t*std::cos(angle)+v*std::sin(angle)));
        }
        for(unsigned i=0;i<contact;i++) {
            const float angle=spiral(i);
            const float r=std::sqrt((i+.5f)/contact);
            ambient[i]=vec3(r*std::cos(angle),std::sqrt(1-r*r),r*std::sin(angle));
        }
    }
    void row(Plane& plane,const Bvh& scene,unsigned j) const {
        const float cell=sx/across;
        for(unsigned i=0;i<across;i++) {
            const vec3 base(left+(i+.5f)*cell,0,-back-(j+.5f)*cell);
            const float pavement=base.x < -bank ? float(hmh::miami::kerb) : 0.f;
            auto out=plane.data()+4*(j*across+i);
            const auto hit=scene.intersect(base+top,-l,height/l.y);
            const float z=hit ? std::clamp(1-hit.t*l.y/height,0.f,1.f) : 0.f;
            const auto word=unsigned(std::round(65535*z));
            out[2]=std::uint8_t(word>>8);
            out[3]=std::uint8_t(word);
            // The terrace is one kerb higher than the navigable strip.
            const vec3 eye=base+vec3(0,pavement+transport::offset,0);
            unsigned directCount=0,skyCount=0;
            for(unsigned k=0;k<samples;k++) {
                const float x=((k%sub+.5f)/sub-.5f)*cell;
                const float y=((k/sub%sub+.5f)/sub-.5f)*cell;
                directCount+=!scene.blocked(eye+vec3(x,0,y),disc[k]);
            }
            for(const auto& d:ambient) skyCount+=!scene.blocked(eye,d,reach);
            out[0]=std::uint8_t((255*directCount+samples/2)/samples);
            out[1]=std::uint8_t((255*skyCount+contact/2)/contact);
        }
    }
};
} // namespace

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
    const Solar rays;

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
            for(unsigned j=worker;j<along;j+=workers) rays.row(layers.solar,tracer.surfaces(),j);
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
