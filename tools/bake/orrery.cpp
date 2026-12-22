#include "set.hpp"
#include "render/gi/orbital.hpp"
#include "world/airspace.hpp"
#include "flight-blocking.hpp"
#include <engine/assets/pack.hpp>
#include <atomic>
#include <future>
#include <iostream>
#include <numbers>
#include <thread>

namespace {
using namespace hmh::gi;
using namespace hmh::gi::orbital;
namespace r=engine::render;

template<class F> void dispatch(unsigned jobs,unsigned count,F fn) {
    std::atomic_uint next{};
    std::vector<std::future<void>> pool;
    for(unsigned i=0;i<jobs;++i) pool.emplace_back(std::async(std::launch::async,[&] {
        for(auto j=next.fetch_add(1);j<count;j=next.fetch_add(1)) fn(j);
    }));
    for(auto& job:pool) job.get();
}

struct Hemisphere {
    std::array<vec3,samples> cosine;
    std::array<vec3,disc> rays,offsets;
    explicit Hemisphere(vec3 l) {
        const auto pattern=[](unsigned i,unsigned n) {
            const float angle=i*std::numbers::pi_v<float>*(3-std::sqrt(5.f));
            const auto r=std::sqrt((i+.5f)/n);
            return vec3(r*std::cos(angle),std::sqrt(1-r*r),r*std::sin(angle));
        };
        const auto right=glm::normalize(glm::cross(l,vec3(0,1,0)));
        const auto upAxis=glm::cross(right,l);
        for(unsigned i=0;i<samples;++i) cosine[i]=pattern(i,samples);
        for(unsigned i=0;i<disc;++i) {
            const auto d=pattern(i,disc);
            rays[i]=glm::normalize(l+spread*(right*d.x+upAxis*d.z));
            offsets[i]=vec3(d.z,0,-d.x)*aperture;
        }
    }
};

void shadows(unsigned jobs,const Bvh& hardware,const Hemisphere& sun,Field& grip) {
    dispatch(jobs,rows,[&](unsigned j) {
        for(unsigned i=0;i<columns;++i) for(unsigned k=0;k<levels;++k) {
            const vec3 centre{(i+.5f)*pitch-span/2,glm::mix(bottom,top,float(k)/(levels-1)),-from-(j+.5f)*pitch};
            unsigned dark=0;
            for(unsigned t=0;t<disc;++t) dark+=hardware.blocked(centre+sun.offsets[t],sun.rays[t]);
            grip[(j*columns+i)*levels+k]=std::uint8_t(.5f+255*float(dark)/disc);
        }
    });
}

// Integrate the surface supporting each corner. A solar leaf and a
// long bar both end inside a frame. A point sample at the joint would
// incorrectly put the whole face in shadow. Choose faces by area, then
// weight by the corner's barycentric basis function. Its marginal is
// Beta(2,2), the median of three uniform samples.
struct Fan {
    struct Facet { vec3 u,v; float area; };
    std::vector<Facet> triangles;
    void add(vec3 u,vec3 v) {
        const auto area=glm::length(glm::cross(u,v));
        if(area>0) triangles.push_back({u,v,area+(triangles.empty()?0:triangles.back().area)});
    }
    vec3 at(unsigned k) const {
        if(triangles.empty()) return {};
        // Five Halton dimensions. Reserve base two for alternating
        // front/back samples on thin cloth, and reuse the set on seams.
        static const auto pattern=[] {
            std::array<vec3,samples> points;
            for(unsigned j=0;j<samples;++j) {
                const auto radical=[&](unsigned base) {
                    float p=0,weight=1;
                    for(auto v=j+1;v;v/=base) {
                        weight/=base;
                        p+=weight*(v%base);
                    }
                    return p;
                };
                const auto a=radical(5),b=radical(7),c=radical(11);
                points[j]={radical(3),std::clamp(c,std::min(a,b),std::max(a,b)),radical(13)};
            }
            return points;
        }();
        const auto seed=pattern[k];
        const auto q=seed.x*triangles.back().area;
        const auto& tri=*std::ranges::lower_bound(triangles,q,{},&Facet::area);
        return glm::mix(tri.u,tri.v,seed.z)*seed.y;
    }
};

// Shared pieces keep a single short-range self-visibility term. Do not
// imprint a passing neighbour onto a rotating crown or the other flyers.
// For static one-off braces and mounts the entire truss casts into the bake.
void bakeSet(unsigned jobs,r::Scene& scene,Light& table,bool space,bool fixed) {
    const auto sun=glm::normalize(space ? key : star);
    const auto sky=space ? +[](vec3 d) {
        return glm::mix(deep,earthshine,glm::clamp(.5f+.5f*glm::dot(d,glm::normalize(pole)),0.f,1.f));
    } : +[](vec3 d) {return glm::mix(down,up,.5f+.5f*d.y);};
    const Hemisphere pattern(sun);
    const Tracer tracer(bake::geometry(scene,paint),Lighting{sun,space?beam:warm,sky});
    constexpr auto empty=~0u;
    std::vector<unsigned> ids(scene.vertices.size(),empty);
    std::vector<std::uint8_t> shared(scene.vertices.size());
    std::vector<std::uint8_t> cloth(scene.vertices.size());
    std::vector<Fan> footprints(scene.vertices.size());
    for(auto& d:scene.draws) {
        const auto& mat=scene.materials[d.material];
        for(unsigned i=d.firstIndex;i<d.firstIndex+d.indexCount;++i) {
            const auto id=scene.indices[i];
            if(ids[id]==empty) ids[id]=d.node;
            if(d.node!=ids[id]) shared[id]=1;
            if(mat.doubleSided) cloth[id]=1;
            if(ids[id]!=d.node) continue;
            const auto start=i-(i-d.firstIndex)%3;
            const auto offset=[&](unsigned delta) {
                const auto other=scene.indices[start+(i-start+delta)%3];
                const auto p=scene.vertices[other].position-scene.vertices[id].position;
                return glm::mat3(scene.nodes[d.node].world)*p;
            };
            footprints[id].add(offset(1),offset(2));
        }
    }
    std::cout<<(fixed?"Station":space?"Equipment":"Formation")<<" · "
        <<tracer.surfaces().triangles().size()<<" triangles, "
        <<(ids.size()-std::ranges::count(ids,empty))*samples<<" primary paths"<<std::endl;
    if(fixed) shadows(jobs,tracer.surfaces(),pattern,table.grip);
    dispatch(jobs,unsigned(ids.size()),[&](unsigned i) {
        if(ids[i]==empty) return;
        const auto& v=scene.vertices[i];
        const auto& node=scene.nodes[ids[i]];
        const auto& m=node.world;
        const auto n=glm::normalize(glm::transpose(glm::inverse(glm::mat3(m)))*v.normal);
        const auto point=vec3(m*glm::vec4(v.position,1));
        const auto axis=std::abs(n.x)<std::abs(n.z) ? vec3(1,0,0) : vec3(0,0,1);
        const auto u=glm::normalize(glm::cross(axis,n)),w=glm::cross(n,u);
        const auto still=fixed && !shared[i] && !node.name.starts_with("Wing-");
        vec3 incoming{},ceiling{};
        // A two-sided strip has only one per-vertex channel. Sample
        // both sides at separate positions one fabrication joint apart.
        for(unsigned k=0;k<samples;++k) {
            const auto t=cloth[i] ? (k%2 ? -1.f : 1.f) : 1.f;
            const auto d=pattern.cosine[k];
            const auto direction=d.x*u+t*d.y*n+d.z*w;
            const auto open=sky(direction);
            incoming+=tracer.radiance(point+footprints[i].at(k)+n*(t*epsilon),direction,k);
            ceiling+=open;
        }
        const auto ratio=glm::sqrt(glm::clamp(incoming/(gain*ceiling),0.f,1.f));
        auto* pixel=table.surface.data()+i*4;
        for(unsigned k=0;k<3;++k) pixel[k]=std::uint8_t(.5f+255*ratio[k]);
        const auto side=glm::dot(sun,n)>=0 ? n : -n;
        unsigned blocked=0;
        for(unsigned k=0;k<disc;++k)
            blocked+=tracer.surfaces().blocked(point+footprints[i].at(k)+side*epsilon,
                                               pattern.rays[k],still ? infinity : reach);
        pixel[3]=std::uint8_t(.5f+255.f*(1.f-float(blocked)/disc));
    });
}
}

int main(int argc,char** argv) try {
    if(argc!=4) throw std::invalid_argument("bake-orrery SCENE OUT WORKERS");
    const auto jobs=unsigned(std::stoul(argv[3]));
    if(!jobs || jobs>std::max(1u,std::thread::hardware_concurrency())) throw std::invalid_argument("Workers");
    auto scene=engine::assets::loadScene(argv[1],{.validateSurface=true});
    hmh::world::Airspace air;
    air.prepare(scene,0);
    // Loose tabs share the socket of the door, then lift away from the
    // face by half a load depth at their closest point in the animation.
    for(auto& node:scene.nodes) if(node.name.starts_with("Flake-"))
        node.local[3].z+=float(hmh::flight::depth/2+hmh::flight::motion::clearance);
    scene.updateWorld();
    Light result{Field(scene.vertices.size()*4),Field(laneBytes)};
    auto draws=scene.draws;
    for(unsigned group=0;group<3;++group) {
        scene.draws.clear();
        for(const auto& d:draws) {
            const unsigned kind=!air.station(d.node) ? 0 : air.moving(d.node) ? 1 : 2;
            if(kind==group) scene.draws.push_back(d);
        }
        bakeSet(jobs,scene,result,group!=0,group==2);
    }
    const auto h=result.header();
    std::ofstream out(argv[2],std::ios::binary);
    out.write(reinterpret_cast<const char*>(h.data()),sizeof(h));
    for(auto* field:{&result.surface,&result.grip})
        out.write(reinterpret_cast<const char*>(field->data()),std::streamsize(field->size()));
    out.close();
    if(!out) throw std::runtime_error("Cannot write the orbital field");
    return 0;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
