#pragma once
#include "render/gi/neon.hpp"
#include <future>
#include <iostream>
#include <numbers>

namespace hmh::gi::windows {
struct Point {
    vec3 position{},normal{};
    bool enabled{};
};
using namespace neon;

inline bool local(const std::string& name) {
    for(auto prefix:{"Unit-","Kerb-","Guide-","Cooler-","Station-","Arcade-","Entry-",
                     "Stand-","Queue-","Pedestal-","Shop-"})
        if(name.starts_with(prefix)) return true;
    return false;
}

// Bias only the narrow, horizontal light bars below the shop roof.
// The emissive glass in the camera and the shape of each lamp stay intact.
inline void reflectors(std::vector<Triangle>& tris) {
    for(auto& t:tris) {
        if(t.emission==vec3(0)) continue;
        const auto y=(t.a.y+t.b.y+t.c.y)/3.f;
        if(y>ceilingLow && y<ceilingHigh && t.a.y==t.b.y && t.a.y==t.c.y)
            t.emission*=reflector;
    }
}

inline vec3 reflected(const Point& point,const Tracer& tracer) {
    const vec3 n=point.normal;
    const auto p=point.position+n*transport::offset;
    vec3 light(0);
    float weight=0;
    for(unsigned sample=0;sample<transport::paths;++sample) {
        const auto d=directions()[sample];
        const float cosine=glm::dot(n,d);
        if(cosine>0) {
            light+=cosine*tracer.radiance(p,d,sample,windowBounces);
            weight+=cosine;
        }
    }
    // The clear-sky source is excluded from the sky sampler.
    const vec3 l=glm::normalize(sun);
    const auto cosine=std::max(0.f,glm::dot(l,n));
    const bool key=cosine>0 && !tracer.surfaces().blocked(p,l);
    return light/weight+(key ? direct*cosine/std::numbers::pi_v<float> : vec3(0));
}

inline Returns counters(const engine::render::Scene& stage,const Tracer& tracer,unsigned jobs) {
    std::vector<Point> points(stage.vertices.size());
    std::vector<Index> triangles;
    // Keep the first placement of a shared mesh as its reference. The
    // return travels with the unit when a counter moves to another bay.
    std::vector<bool> seen(stage.indices.size());
    // A shop display can instance the very same cabinet as a moving
    // gate. Preserve the original colour on every copy in that case.
    for(const auto& d:stage.draws)
        if(!local(stage.nodes[d.node].name)) seen[d.firstIndex]=true;
    for(const auto& d:stage.draws) {
        const auto& m=stage.materials[d.material];
        const auto& node=stage.nodes[d.node];
        if(seen[d.firstIndex] || !local(node.name) || vec3(m.emissive)!=vec3(0)) continue;
        seen[d.firstIndex]=true;
        const auto normals=glm::transpose(glm::inverse(glm::mat3(node.world)));
        for(unsigned j=d.firstIndex;j<d.firstIndex+d.indexCount;j++) {
            const auto i=stage.indices[j];
            const auto& v=stage.vertices[i];
            auto& p=points[i];
            if(!p.enabled) p={vec3(node.world*glm::vec4(v.position,1)),glm::normalize(normals*v.normal),true};
            triangles.push_back(i);
        }
    }
    std::vector<vec3> energy(points.size(),vec3(0));
    std::vector<std::future<void>> tasks;
    for(unsigned t=0;t<jobs;++t)
        tasks.emplace_back(std::async(std::launch::async,[&,t]{
            for(auto i=t;i<points.size();i+=jobs)
                if(points[i].enabled) energy[i]=reflected(points[i],tracer);
        }));
    for(auto& item:tasks) item.get();
    // Denoise just the first ring of the indexed surface. Unwelded
    // edges and split normals never share a filter across the seam.
    for(unsigned pass=0;pass<windowRings;++pass) {
        std::vector<vec3> smooth(points.size(),vec3(0));
        std::vector<float> votes(points.size(),0);
        for(std::size_t i=0;i<triangles.size();i+=3) for(unsigned j=0;j<3;++j) {
            const auto a=triangles[i+j], b=triangles[i+(j+1)%3];
            const auto w=std::max(0.f,glm::dot(points[a].normal,points[b].normal));
            smooth[a]+=w*energy[b]; votes[a]+=w;
            smooth[b]+=w*energy[a]; votes[b]+=w;
        }
        for(std::size_t i=0;i<energy.size();++i) if(votes[i]>0)
            energy[i]=(energy[i]+smooth[i]/votes[i])*.5f;
    }
    Returns result(energy.size());
    unsigned active=0;
    double level=0;
    float high=0;
    for(std::size_t i=0;i<energy.size();++i) {
        if(!points[i].enabled) continue;
        const auto e=energy[i];
        const float peak=std::max({e.r,e.g,e.b});
        if(!glm::all(glm::greaterThanEqual(e,vec3(0))) || !std::isfinite(peak))
            throw std::runtime_error("Invalid surface irradiance");
        const vec3 hue=peak>0 ? e/peak : vec3(1);
        const auto byte=[](float x){return std::uint8_t(std::round(x*255.f));};
        result[i]={byte(hue.r),byte(hue.g),byte(hue.b),
                   std::uint8_t(std::clamp(std::round(peak*255.f/windowRange),1.f,254.f))};
        ++active; level+=peak; high=std::max(high,peak);
    }
    if(!active) throw std::runtime_error("Missing receivers in Tokyo pack");
    std::cout<<active<<" static window vertices. Mean peak "<<level/active<<", maximum "<<high<<std::endl;
    return result;
}
} // namespace hmh::gi::windows
