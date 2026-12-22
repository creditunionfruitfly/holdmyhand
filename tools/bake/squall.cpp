// Offline double light sweep and front-to-back volume integration. All
// roughness is in the density field, independent of the viewing ray.
#if defined(HMH_CIRRUS)
#include "render/gi/cirrus.hpp"
#include "frost-config.hpp"
#elif defined(HMH_PEARL)
#include "render/gi/pearl.hpp"
#include "night-config.hpp"
#elif defined(HMH_SMOKE)
#include "render/gi/smoke.hpp"
#include "ember-config.hpp"
#else
#include "render/gi/squall.hpp"
#endif
#include "core/simulation.hpp"
#include <atomic>
#include <iostream>
#include <numbers>
#include <thread>

namespace {
#if defined(HMH_CIRRUS)
using namespace hmh::gi::cirrus;
using hmh::gi::frost::sun;
#elif defined(HMH_PEARL)
using namespace hmh::gi::pearl;
using hmh::gi::night::sun;
#elif defined(HMH_SMOKE)
using namespace hmh::gi::smoke;
using hmh::gi::ember::sun;
#else
using namespace hmh::gi::squall;
using hmh::gi::tide::sun;
#endif
using glm::vec2;
using glm::vec3;
using glm::mix;
constexpr float pi=std::numbers::pi_v<float>;

struct Volume {
    // Trilinear value noise shares its boundary with the next tile.
    std::vector<float> knots;
    struct Cell {
        float mass{}, direct{}, sky{};
    };
    std::vector<Cell> fluid;
    Volume():knots(grain*grain*grain),fluid(depth*depth*levels) {
        hmh::Sfc32 random(hmh::config::seed);
        for(auto& n:knots)
            n=2.f*(float(random.next())/float(std::numeric_limits<std::uint32_t>::max()))-1;
    }
    static unsigned index(unsigned x,unsigned y,unsigned z) {return x+depth*(z+depth*y);}
    float noise(vec3 p) const {
        const auto b=glm::ivec3(glm::floor(p));
        vec3 u=glm::fract(p);
        u=u*u*(3.f-2.f*u);
        const auto knot=[&](unsigned x,unsigned y,unsigned z) {
            constexpr unsigned mask=grain-1;
            return knots[(x&mask)+grain*((y&mask)+grain*(z&mask))];
        };
        const auto slab=[&](int z) {
            const auto strip=[&](int y) {return mix(knot(b.x,y,z),knot(b.x+1,y,z),u.x);};
            return mix(strip(b.y),strip(b.y+1),u.y);
        };
        return mix(slab(b.z),slab(b.z+1),u.z);
    }
    float coverage(vec3 p) const {
#ifdef HMH_SMOKE
        // Wind shears the tops into long filaments. Pull the bases
        // down to the horizon. Turbulence follows the rolling eddies.
        const auto height=p.y;
        const auto eddy=noise(p/wavelength);
        const auto curl=noise(p/(wavelength*radius)+vec3(eddy));
        const auto pull=glm::smoothstep(float(origin),float(top),height);
        p.x-=scatter*height+curl*wavelength;
        p.z+=eddy*wavelength*scatter;
        p.y=height+(1-pull)*(float(origin)+soft*wavelength)
            +wavelength*soft*(curl+eddy);
        p.x+=p.y*std::sin(p.z/depth)*pull;
#endif
#ifdef HMH_CIRRUS
        // Stretch the upper filaments along the shelf. Bend the lower
        // mass in the same wind, keeping the bottom away from the ground.
        const float raw=p.y;
        const float high=glm::smoothstep(float(origin),float(top),raw);
        const float hook=noise(p/(radius*wavelength));
        const float fold=noise((p+hook*wavelength)/wavelength);
        p.y+=wavelength*(hook*density+fold*soft);
        p.x-=high*(p.y+hook*wavelength);
        p.z+=wavelength*(fold*scatter-hook);
#endif
        float closest=std::numeric_limits<float>::max();
        for(const auto& m:banks) {
            const auto q=(p-m.centre)/m.radii;
            closest=std::min(closest,glm::dot(q,q));
        }
        if(closest>=(1+density)*(1+density)) return 0;
        float turbulence=0;
        auto q=p/wavelength;
#ifdef HMH_CIRRUS
        q.x*=1-diffuse*high;
        q.y*=1+radius*high;
        q.z+=fold*scatter;
#endif
        // Permute axes between noise octaves to avoid grid-aligned ridges.
        for(float weight:weights) {
            turbulence+=noise(q)*weight;
            q=2.f*vec3(-q.y,q.z,q.x);
        }
        const auto variation=noise(vec3(q.x,q.z,0)/wavelength);
        const float edge=origin+(1+variation)*wavelength*soft;
        float base=glm::smoothstep(edge,edge+wavelength*soft,p.y);
        float cap=1-glm::smoothstep(float(top)-wavelength*soft,float(top),p.y);
#ifdef HMH_SMOKE
        base=glm::smoothstep(float(origin),origin+soft*wavelength,height);
        const auto wisps=std::clamp(1-height/top,soft,1.f);
        return glm::smoothstep(-soft,soft,1-std::sqrt(closest)+density*turbulence)
               *base*cap*wisps*wisps;
#elif defined(HMH_CIRRUS)
        const auto coverage=glm::smoothstep(-soft,soft,1-std::sqrt(closest)+density*(turbulence+fold*scatter));
        const auto topEdge=1-glm::smoothstep(float(top)-radius,float(top),raw);
        return coverage*base*cap*topEdge*(1-high*diffuse);
#else
        return glm::smoothstep(-soft,soft,1-std::sqrt(closest)+density*turbulence)*base*cap;
#endif
    }
    void slice(unsigned y) {
        for(unsigned z=0;z<depth;z++) for(unsigned x=0;x<depth;x++) {
            vec3 p(float(x)-depth/2,float(y),float(z)-depth/2);
            fluid[index(x,y,z)].mass=coverage(p);
        }
    }
    template<class F>
    auto sample(float x,unsigned y,float z,F get) const {
        const auto a=unsigned(x), b=unsigned(z);
        const auto line=[&](unsigned j) {
            const auto i=index(a,y,j);
            return mix(get(fluid[i]),get(fluid[i+1]),x-a);
        };
        return mix(line(b),line(b+1),z-b);
    }
    void light() {
        // The direct column follows the same oblique light ray as the
        // trees. Sweep straight up separately for the diffuse sky.
        const auto step=sun/sun.y;
        const auto guard=unsigned(std::ceil(std::max(std::abs(step.x),std::abs(step.z))));
        if(guard>=radius) throw std::logic_error("Sun ray outside the volume guard");
        for(unsigned y=top;y-->origin;) {
            for(unsigned z=guard;z<depth-1-guard;z++) for(unsigned x=guard;x<depth-1-guard;x++) {
                auto& cell=fluid[index(x,y,z)];
                auto path=sample(x+step.x,y+1,z+step.z,[](const Cell& v){return v.direct;});
                cell.direct=path+cell.mass*glm::length(step);
                cell.sky=fluid[index(x,y+1,z)].sky+cell.mass;
            }
        }
        // Interpolation crosses the edge of the volume, so empty
        // neighbours carry transmittance in the same units too.
        for(auto& c:fluid) {
            c.direct=std::exp(-extinction*c.direct);
            c.sky=std::exp(-extinction*scatter*c.sky/radius);
        }
    }
    glm::vec4 colour(vec3 ray) const {
        const auto edge=1-glm::smoothstep(0.f,span.x,ray.y);
        const auto haze=std::exp(-ray.y/span.y);
#if defined(HMH_PEARL)
        // Long after sunset. A narrow warm horizon under a wider band
        // of cobalt light. No solar disc in the volume or reflection.
        const float north=glm::smoothstep(-1.f,1.f,glm::dot(ray,glm::normalize(sun)));
        const auto blue=mix(clear,anvil+vec3(0,span.z*scatter,scatter),std::sqrt(haze));
        const auto sky=mix(blue,rim,haze*haze*(diffuse+north*(1-diffuse)));
#elif defined(HMH_CIRRUS)
        const float facing=glm::dot(ray,glm::normalize(sun));
        const float halo=std::exp((facing-1)*wavelength);
        const auto sky=mix(clear,rim,haze)+halo*foam*scatter;
#elif defined(HMH_SMOKE)
        const float facing=glm::dot(ray,glm::normalize(sun));
        const auto aureole=std::exp((facing-1)*wavelength);
        const auto sky=mix(clear,rim,haze)+foam*(aureole+std::exp((facing-1)*depth));
#else
        const auto sky=mix(clear,rim,haze);
#endif
        // Pale spray on the Atlantic, ochre light below the smoke.
        vec3 scatterLight=glm::mix(sky,foam,edge*soft);
        const auto stop=(float(depth/2)-radius)/std::hypot(ray.x,ray.z);
        const auto last=std::min(stop,float(top)/ray.y);
        vec3 total(0.f);
        float access=1;
        const auto plane=[](const Cell& v){return vec3(v.mass,v.direct,v.sky);};
        for(float step=origin/ray.y;step<last;step+=1.f) {
            auto p=ray*step+vec3(depth/2,0,depth/2);
            const auto y=unsigned(p.y);
            auto a=sample(p.x,y,p.z,plane),b=sample(p.x,y+1,p.z,plane);
            const auto media=mix(a,b,p.y-y);
            const auto d=media.x;
            if(d==0) continue;
            const auto skyIn=mix(wet,anvil,media.z);
            const auto beam=media.y;
            const auto salt=glm::smoothstep(0.f,float(depth),step);
#ifdef HMH_SMOKE
            // The sun picks out the hot side of each fold. Darker
            // underbellies separate the smoke from the low dust.
            const auto direct=foam*beam*(soft+scatter*aureole+media.z*media.z);
            const auto incoming=mix(diffuse*skyIn*(media.z+soft)+direct,sky,salt*soft);
#else
            const auto incoming=mix(diffuse*skyIn+foam*beam,sky,salt*scatter);
#endif
            const auto visibility=std::exp(-extinction*d);
            total+=access*(1-visibility)*incoming;
            access*=visibility;
            if(access<1.f/255) break;
        }
        const auto tint=mix(sky,scatterLight,span.z);
        const auto rgb=total+access*tint;
#if defined(HMH_SMOKE) || defined(HMH_PEARL) || defined(HMH_CIRRUS)
        return glm::vec4(glm::sqrt(rgb/gain),1-access);
#else
        return glm::vec4(rgb/gain,1-access);
#endif
    }
};

template<class F>
void run(unsigned count,unsigned workers,F fn) {
    std::atomic_uint next{};
    std::vector<std::jthread> pool;
    pool.reserve(workers);
    for(unsigned i=0;i<workers;i++) pool.emplace_back([&]{
        for(auto id=next.fetch_add(1);id<count;id=next.fetch_add(1)) fn(id);
    });
}
}
int main(int argc,char** argv) try {
    if(argc!=3) throw std::invalid_argument("Expected destination and job count");
    const auto jobs=unsigned(std::stoul(argv[2]));
    if(!jobs || jobs>std::max(1u,std::thread::hardware_concurrency()))
        throw std::invalid_argument("Invalid cloud bake worker count");
    Volume sky;
    run(top-origin,jobs,[&](unsigned i){sky.slice(origin+i);});
    sky.light();
    hmh::gi::tide::Plane image(size);
    run(rows,jobs,[&](unsigned j) {
        const float angle=(j+.5f)*pi/(2*rows);
        const auto up=std::sin(angle), planar=std::cos(angle);
        for(unsigned i=0;i<width;i++) {
            const float a=2*pi*((i+.5f)/width-.5f);
            const vec3 dir(planar*std::sin(a),up,-planar*std::cos(a));
            const auto pixel=sky.colour(dir);
            // Keep the clear gradient between adjacent 8-bit values
            // without introducing colour speckle or temporal shimmer.
            const auto noise=sky.knots[(j*width+i)%sky.knots.size()];
            for(unsigned k=0;k<4;++k) {
                const auto threshold=.5f+(k==3?0.f:noise/2);
                image[4*(i+j*width)+k]=std::uint8_t(std::min(255.f,255*std::clamp(pixel[k],0.f,1.f)+threshold));
            }
        }
    });
    save(image,argv[1]);
    if(load(argv[1]).bytes!=image) throw std::runtime_error("Sky round trip failed");
    std::cout<<width<<" by "<<rows<<" texels with alpha, "<<jobs<<" workers\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
