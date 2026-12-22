#include "set.hpp"
#include "render/gi/night.hpp"
#include "render/gi/lamps.hpp"
#include "render/gi/pearl.hpp"
#include "world/river.hpp"
#include <engine/assets/pack.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <atomic>
#include <future>
#include <iostream>
#include <numbers>
#include <thread>

namespace {
using namespace hmh::gi;
using namespace hmh::gi::night;
using hmh::world::PierFrame;
namespace pier=hmh::neva;
namespace r=engine::render;

template<class F> void dispatch(unsigned jobs,unsigned count,F fn) {
    std::atomic_uint next{};
    std::vector<std::future<void>> pool;
    for(unsigned i=0;i<jobs;i++) pool.emplace_back(std::async(std::launch::async,[&] {
        for(auto j=next.fetch_add(1);j<count;j=next.fetch_add(1)) fn(j);
    }));
    for(auto& job:pool) job.get();
}

vec3 point(const PierFrame& frame,float x,float y) {
    return vec3(frame.centre)+vec3(x*std::cos(frame.heading),y,-x*std::sin(frame.heading));
}

struct Area {
    std::array<vec3,disc> key;
    std::array<vec3,sky> ground;
    Area() {
        const auto l=glm::normalize(sun);
        const auto t=glm::normalize(glm::cross(l,vec3(0,1,0)));
        const auto b=glm::cross(l,t);
        const auto sample=[](unsigned i,unsigned n) {
            const float angle=i*std::numbers::pi_v<float>*(3-std::sqrt(5.f));
            const auto r=std::sqrt((i+.5f)/n);
            return vec3(r*std::cos(angle),std::sqrt(1-r*r),r*std::sin(angle));
        };
        for(unsigned i=0;i<disc;++i) {
            const auto u=sample(i,disc);
            key[i]=glm::normalize(l+spread*(t*u.x+b*u.z));
        }
        for(unsigned i=0;i<sky;++i) ground[i]=sample(i,sky);
    }

    void row(const Bvh& scene,Plane& plane,unsigned j) const {
        const float cell=span/across;
        const auto frame=PierFrame(from+(j+.5)*cell);
        for(unsigned i=0;i<across;i++) {
            auto* pixel=plane.data()+4*(j*across+i);
            const auto base=point(frame,(i+.5f)*cell-span/2,float(pier::joint));
            unsigned ambient=0;
            for(auto ray:ground) ambient+=!scene.blocked(base,ray,reach);
            pixel[1]=std::uint8_t((255*ambient+sky/2)/sky);
            for(unsigned k=0;k<3;k++) {
                const auto eye=base+vec3(0,height*k/2,0);
                unsigned open=0;
                for(unsigned t=0;t<disc;t++) {
                    const auto x=((t%sub+.5f)/sub-.5f)*cell;
                    const auto z=((t/sub%sub+.5f)/sub-.5f)*cell;
                    open+=!scene.blocked(eye+vec3(x,0,z),key[t]);
                }
                pixel[k?k+1:0]=std::uint8_t((255*open+disc/2)/disc);
            }
        }
    }
};

void probes(Environment& field,const Tracer& tracer,unsigned workers) {
    dispatch(workers,nz,[&](unsigned z){
        const PierFrame frame(start.z+z*steps.z);
        for(unsigned y=0;y<ny;y++) for(unsigned x=0;x<nx;x++) {
            const auto eye=point(frame,start.x+x*steps.x,start.y+y*steps.y);
            const auto coefficients=project(tracer.trace(eye));
            for(unsigned k=0;k<coefficients.size();k++) {
                const auto sample=coefficients[k]+(k?bias:0.f);
                if(glm::any(glm::lessThan(sample,vec3(0))))
                    throw std::runtime_error("White Night coefficient bias at "+std::to_string(z));
                flood::ibl::store(field,at(k,z,x,y),sample);
            }
        }
    });
    // Resample the filtered octahedra in linear radiance, not half words.
    constexpr unsigned side=flood::face;
    std::array<vec3,side*side*4> maps{};
    bake::specular(tracer,capture,[&](unsigned k,unsigned x,unsigned y,const auto* p){
        auto& c=maps[x+side*(y+k*side)];
        for(unsigned a=0;a<3;a++) c[a]=glm::unpackHalf1x16(p[a]);
    });
    for(unsigned k=0;k<4;k++) for(unsigned y=0;y<face;y++) for(unsigned x=0;x<face;x++) {
        const auto coordinate=[](unsigned x){return (float(x)+.5f)*side/face-.5f;};
        const float a=coordinate(x),b=coordinate(y);
        const unsigned i=unsigned(a),j=unsigned(b);
        const auto row=[&](unsigned line) {
            const auto p=i+side*(line+side*k);
            return glm::mix(maps[p],maps[p+1],a-i);
        };
        flood::ibl::store(field,reflection(k,x,y),glm::mix(row(j),row(j+1),b-j));
    }
}

bool dynamic(std::string_view name) {
    for(const auto prefix:{"Camera-","Dimple-","Tail-","Asteroid-","Burst-","Spray-",
                           "Jet-","Comb-","Wash-"})
        if(name.starts_with(prefix)) return true;
    return false;
}

constexpr float water=float(pier::water);
void panorama(const Tracer& stage,const Tracer& iron,vec3 eye,Plane& sheet,unsigned id,unsigned j) {
    const float heightAt=water-eye.y;
    for(unsigned i=0;i<columns;i++) {
        auto* out=sheet.data()+4*((id*lines+j)*columns+i);
        vec3 rgb(0);
        float distance=0;
        for(unsigned t=0;t<sub*sub;++t) {
            const float a=glm::radians(base+arc*(i+(t%sub+.5f)/sub)/columns);
            const float h=glm::radians(elevation*(j+(t/sub+.5f)/sub)/lines);
            const vec3 dir(std::sin(a)*std::cos(h),std::sin(h),-std::cos(a)*std::cos(h));
            // Do not reflect the underside of the walk. The trace starts
            // at the virtual eye ray's intersection with the water.
            const auto fog=heightAt/dir.y;
            auto origin=eye+dir*fog;
            origin.y=water+transport::offset;
            const auto first=stage.surfaces().intersect(origin,dir);
            const auto span=first?first.t:infinity;
            const auto truss=iron.surfaces().intersect(origin,dir,span);
            const auto path=(i+columns*j)*sub*sub+t;
            const auto ray=(truss?iron:stage).radiance(origin,dir,path);
            rgb+=ray;
            const auto length=truss?truss.t:span;
            distance+=std::log2(std::min(range,length+fog))/std::log2(range);
        }
        const auto colour=glm::sqrt(glm::clamp(rgb/(gain*(sub*sub)),0.f,1.f));
        for(unsigned k=0;k<3;k++) out[k]=std::uint8_t(.5f+colour[k]*255);
        out[3]=std::uint8_t(.5f+255*distance/(sub*sub));
    }
}

void mirrors(const Tracer& stage,r::Scene& leaves,const Lighting& light,Plane& sheet,unsigned jobs) {
    for(unsigned k=0;k<views;k++) {
        const auto m=from+k*hmh::config::chunkMetres;
        const auto lift=pier::lift*glm::smoothstep(pier::start,pier::last,double(m));
        for(auto& node:leaves.nodes) if(node.name.starts_with("Leaf-"))
            node.world=glm::rotate(node.local,float(glm::radians(lift)),vec3(0,0,1));
        const Tracer iron(bake::geometry(leaves,paint,true),light);
        auto eye=point(PierFrame(m),0,height);
        eye.y=2*water-eye.y;
        dispatch(jobs,lines,[&](unsigned j){panorama(stage,iron,eye,sheet,k,j);});
        std::cout<<"Reflected eye "<<m<<" m"<<std::endl;
    }
}
}

int main(int argc,char** argv) try {
    if(argc!=6) throw std::invalid_argument("Expected stage, Paris field, output, jobs, sky");
    const auto workers=unsigned(std::stoul(argv[4]));
    if(!workers || workers>std::max(1u,std::thread::hardware_concurrency()))
        throw std::invalid_argument("Invalid light worker count");
    auto stage=engine::assets::loadScene(argv[1],{.validateSurface=true});
    stage.updateWorld();
    illuminate(stage);
    auto art=pearl::load(argv[5]);
    const Lighting light{sun,direct,[&](vec3 ray){return pearl::sample(art,ray);}};
    auto leaves=stage.draws;
    std::erase_if(leaves,[&](auto& d){return !stage.nodes[d.node].name.starts_with("Leaf-");});
    std::erase_if(stage.draws,[&](auto& d){
        const auto& key=stage.nodes[d.node].name;
        return dynamic(key) || key.starts_with("Leaf-");
    });
    const Tracer tracer(bake::geometry(stage,paint,true),light);
    stage.draws=std::move(leaves);
    std::cout<<tracer.surfaces().triangles().size()<<" bank triangles, "
             <<band*transport::paths<<" paths, "<<across*along*(disc*3+sky)
             <<" access rays, "<<views*lines*columns*sub*sub<<" reflected rays"<<std::endl;
    auto env=grid::load(argv[2]);
    auto block=allocate();
    probes(block,tracer,workers);
    install(env,block);
    std::cout<<"Verified all daylight strips"<<std::endl;
    Layers planes{Plane(accessBytes),Plane(imageBytes)};
    const Area area;
    dispatch(workers,along,[&](unsigned j){area.row(tracer.surfaces(),planes.access,j);});
    mirrors(tracer,stage,light,planes.mirror,workers);
    save(block,planes,argv[3]);
    std::cout<<"Wrote "<<argv[3]<<std::endl;
    return 0;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
