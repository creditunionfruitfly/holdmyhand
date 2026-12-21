#include "set.hpp"
#include "render/gi/frost.hpp"
#include "render/gi/cirrus.hpp"
#include "world/shelf.hpp"
#include <engine/assets/pack.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <atomic>
#include <future>
#include <iostream>
#include <numbers>
#include <thread>

namespace {
using namespace hmh::gi;
using namespace hmh::gi::frost;
using hmh::world::ShelfFrame;
namespace ice=hmh::polar;
namespace r=engine::render;

template<class F> void dispatch(unsigned jobs,unsigned count,F fn) {
    std::atomic_uint next{};
    std::vector<std::future<void>> pool;
    for(unsigned i=0;i<jobs;i++) pool.emplace_back(std::async(std::launch::async,[&] {
        for(auto j=next.fetch_add(1);j<count;j=next.fetch_add(1)) fn(j);
    }));
    for(auto& job:pool) job.get();
}

vec3 point(const ShelfFrame& frame,float x,float y) {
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
        const auto frame=ShelfFrame(from+(j+.5)*cell);
        for(unsigned i=0;i<across;i++) {
            auto* pixel=plane.data()+4*(j*across+i);
            const auto base=point(frame,(i+.5f)*cell-span/2,float(ice::joint));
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

void probes(Words& field,const Tracer& tracer,const Area& area,unsigned workers) {
    dispatch(workers,nz,[&](unsigned z){
        const ShelfFrame frame(start.z+z*steps.z);
        for(unsigned y=0;y<ny;y++) for(unsigned x=0;x<nx;x++) {
            const auto eye=point(frame,start.x+x*steps.x,start.y+y*steps.y);
            const auto coefficients=project(tracer.trace(eye));
            for(unsigned k=0;k<coefficients.size();k++) {
                const auto c=coefficients[k]+(k?bias:0.f);
                if(glm::any(glm::lessThan(c,vec3(0))))
                    throw std::runtime_error("Ice coefficient bias at "+std::to_string(z));
                for(unsigned j=0;j<3;j++) field[at(3*k+j,z,x,y)]=glm::packHalf1x16(c[j]);
            }
            float clear{};
            for(auto ray:area.ground) if(!tracer.surfaces().blocked(eye,ray)) clear++;
            field[at(lanes-1,z,x,y)]=glm::packHalf1x16(clear/sky);
        }
    });
}

void glossy(Words& field,const Tracer& tracer,unsigned room,vec3 camera) {
    const auto at=point(ShelfFrame(camera.z),camera.x,camera.y);
    camera={at.x,at.y,-at.z};
    // Resample the filtered octahedra in linear radiance, not half words.
    constexpr unsigned side=flood::face;
    std::array<vec3,side*side*4> maps{};
    bake::specular(tracer,camera,[&](unsigned k,unsigned x,unsigned y,const auto* p){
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
        const auto colour=glm::mix(row(j),row(j+1),b-j);
        for(unsigned a=0;a<3;a++) field[reflection(room,k,x,y)+a]=glm::packHalf1x16(colour[a]);
    }
}

// Vertex detail is for the outlying faces, distant rock and chambers.
// Keep moving props out of this pass and let the running strip take its
// own high-resolution lighting and contact solve in the fragment program.
void faces(const Tracer& tracer,const r::Scene& scene,const Area& area,Plane& sheet,unsigned jobs) {
    constexpr auto blank=~0u,shared=blank-1;
    std::vector<unsigned> ids(scene.vertices.size(),blank);
    for(const auto& d:scene.draws) {
        const auto& name=scene.nodes[d.node].name;
        if(name.starts_with("Sheet-") || name.starts_with("Drift-") || name.starts_with("Berg-") ||
           name.starts_with("Fjord-") || name.starts_with("Staff-") || name.starts_with("Fly-")) continue;
        for(unsigned i=d.firstIndex;i<d.firstIndex+d.indexCount;++i) {
            auto& slot=ids[scene.indices[i]];
            slot=slot==blank || slot==d.node ? d.node : shared;
        }
    }
    dispatch(jobs,unsigned(ids.size()),[&](unsigned i) {
        if(ids[i]>=shared) return;
        const auto& v=scene.vertices[i];
        const auto& world=scene.nodes[ids[i]].world;
        const auto n=glm::normalize(glm::transpose(glm::inverse(glm::mat3(world)))*v.normal);
        const auto p=vec3(world*glm::vec4(v.position,1))+n*float(ice::joint);
        const auto axis=std::abs(n.x)<std::abs(n.z)?vec3(1,0,0):vec3(0,0,1);
        const auto u=glm::normalize(glm::cross(axis,n)),w=glm::cross(n,u);
        // Use correlated cosine directions to avoid salt and pepper at
        // the seams of the independently exported surface patches.
        vec3 incoming{};
        for(unsigned k=0;k<sky;++k) {
            const auto a=area.ground[k];
            incoming+=tracer.radiance(p,a.x*u+a.y*n+a.z*w,k);
        }
        const auto rgb=glm::sqrt(glm::clamp(incoming/(gain*sky),0.f,1.f));
        auto* dest=sheet.data()+4*i;
        for(unsigned c=0;c<3;++c) dest[c]=std::uint8_t(.5f+rgb[c]*255);
        unsigned open{};
        for(auto l:area.key) open+=!tracer.surfaces().blocked(p,l);
        dest[3]=std::uint8_t((open*254+disc/2)/disc);
    });
}

bool falling(std::string_view name) {
    return name.starts_with("Tower-") || name.starts_with("Splinter-");
}
bool dynamic(std::string_view name) {
    for(const auto prefix:{"Punch-","Swash-","Wall-","Lace-","Bank-","Snow-","Tumble-","Puff-",
                           "FootL-","FootR-","WingL-","WingR-","Bird-","Look-"})
        if(name.starts_with(prefix)) return true;
    return false;
}

constexpr float water=float(ice::water);
void panorama(const Tracer& stage,const Tracer& moving,vec3 eye,Plane& sheet,unsigned id,unsigned j) {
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
            const auto front=moving.surfaces().intersect(origin,dir,span);
            const auto path=(i+columns*j)*sub*sub+t;
            const auto ray=(front?moving:stage).radiance(origin,dir,path);
            rgb+=ray;
            const auto length=front?front.t:span;
            distance+=std::log2(std::min(range,length+fog))/std::log2(range);
        }
        const auto colour=glm::sqrt(glm::clamp(rgb/(gain*(sub*sub)),0.f,1.f));
        for(unsigned k=0;k<3;k++) out[k]=std::uint8_t(.5f+colour[k]*255);
        out[3]=std::uint8_t(.5f+255*distance/(sub*sub));
    }
}

// One radial scan per ground cell. Cache upper hemisphere radiance and
// distance to the *first* wall. The runner sees the same six skylights in
// reflection, even when displaced from the survey centre. The roof texture
// shares a binding with the three-height contact test, never its texels.
void roof(const Tracer& stage,Plane& sheet,unsigned j) {
    for(unsigned i=0;i<across;++i) {
        auto* out=sheet.data()+4*((along+j)*across+i);
        vec3 rgb{};
        float reachSum=0;
        for(unsigned t=0;t<sub*sub;++t) {
            const auto u=(i+(t%sub+.5f)/sub)/across;
            const auto v=(j+(t/sub+.5f)/sub)/lining;
            const auto m=glm::mix(ceilingStart,ceilingEnd,v);
            const auto a=std::numbers::pi_v<float>*(u-.5f);
            const vec3 ray(std::sin(a),std::cos(a),0);
            const vec3 origin=point(ShelfFrame(m),0,float(ice::joint));
            const auto first=stage.surfaces().intersect(origin,ray);
            rgb+=stage.radiance(origin,ray,(j*across+i)*sub*sub+t);
            reachSum+=first?std::min(first.t/(2*loft),1.f):1.f;
        }
        const auto colour=glm::sqrt(glm::clamp(rgb/(gain*(sub*sub)),0.f,1.f));
        for(unsigned k=0;k<3;++k) out[k]=std::uint8_t(.5f+colour[k]*255);
        out[3]=std::uint8_t(.5f+255*reachSum/(sub*sub));
    }
}

void mirrors(const Tracer& stage,r::Scene& leaves,const Lighting& light,Plane& sheet,unsigned jobs) {
    for(unsigned k=0;k<views;k++) {
        const double m=stationAt(k);
        if(m>ice::impact) std::erase_if(leaves.draws,[&](const auto& d){
            return leaves.nodes[d.node].name.starts_with("Splinter-");
        });
        for(auto& node:leaves.nodes) if(falling(node.name)) {
            const unsigned leaf=unsigned(std::stoul(node.name.substr(node.name.find('-')+1)));
            const auto pose=hmh::world::Calving::slab(leaf,m,node.name.starts_with("Splinter-"));
            node.world=glm::mat4(glm::dmat4(node.local)*pose);
        }
        const Tracer moving(bake::geometry(leaves,paint),light);
        auto eye=point(ShelfFrame(m),0,height);
        eye.y=2*water-eye.y;
        dispatch(jobs,lines,[&](unsigned j){panorama(stage,moving,eye,sheet,k,j);});
        std::cout<<"Reflected eye "<<m<<" m"<<std::endl;
    }
}
}

int main(int argc,char** argv) try {
    if(argc!=6) throw std::invalid_argument("Expected ice, Paris field, output, jobs, sky");
    const auto jobs=unsigned(std::stoul(argv[4]));
    if(!jobs || jobs>std::max(1u,std::thread::hardware_concurrency()))
        throw std::invalid_argument("Invalid light worker count");
    auto stage=engine::assets::loadScene(argv[1],{.validateSurface=true});
    stage.updateWorld();
    auto art=cirrus::load(argv[5]);
    const Lighting light{sun,direct,[&](vec3 ray){return cirrus::sample(art,ray);}};
    auto leaves=stage.draws;
    std::erase_if(leaves,[&](auto& d){return !falling(stage.nodes[d.node].name);});
    // Both low arches and both open crevasses are fixed in space. A
    // seeded blade, a moving tongue and the last plug cannot be baked.
    for(auto& node:stage.nodes) if(node.name.starts_with("Gate-")) {
        const auto h=ice::gates.at(std::stoul(node.name.substr(5))).hazard;
        if(h==ice::Hazard::arch || h==ice::Hazard::slot) node.name="Fixed-"+node.name;
    }
    std::erase_if(stage.draws,[&](auto& d) {
        const auto& name=stage.nodes[d.node].name;
        return name.starts_with("Gate-") || dynamic(name) || falling(name);
    });
    const Tracer tracer(bake::geometry(stage,paint),light);
    std::cout<<tracer.surfaces().triangles().size()<<" ice triangles, "
             <<band*transport::paths<<" paths, "<<across*along*(disc*3+sky)
             <<" access rays, "<<views*lines*columns*sub*sub<<" reflected rays"<<std::endl;
    auto env=grid::load(argv[2]);
    const Area area;
    Words field(words);
    probes(field,tracer,area,jobs);
    glossy(field,tracer,0,capture);
    glossy(field,tracer,1,inside);
    install(env,field);
    std::cout<<"Two rooms. Verified the bridge coverage lanes."<<std::endl;
    Layers planes{Plane(accessBytes),Plane(imageBytes),Plane(4*stage.vertices.size(),255)};
    faces(tracer,stage,area,planes.surface,jobs);
    std::cout<<"Wrote static face lighting"<<std::endl;
    dispatch(jobs,along,[&](unsigned j){area.row(tracer.surfaces(),planes.access,j);});
    dispatch(jobs,lining,[&](unsigned j){roof(tracer,planes.access,j);});
    stage.draws=std::move(leaves);
    mirrors(tracer,stage,light,planes.mirror,jobs);
    save(field,planes,argv[3]);
    std::cout<<"Wrote "<<argv[3]<<std::endl;
    return 0;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
