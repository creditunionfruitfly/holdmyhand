#pragma once
#include "render/gi/flood.hpp"
#include <engine/render/scene.hpp>
#include <engine/materials/probes.hpp>

namespace hmh::gi::bake {

inline std::vector<Triangle> geometry(const engine::render::Scene& set, std::span<const flood::Return> paintTable,
                                      bool tintEmitters=false) {
    std::vector<Triangle> triangles;
    for (const auto& d : set.draws) {
        const auto& node=set.nodes[d.node];
        if (node.name.starts_with("Gate-") || node.name.starts_with("Orbit-") ||
            node.name.starts_with("Regulator-") || node.name.starts_with("Streamer-")) continue;
        const auto& mat=set.materials[d.material];
        vec3 paint=mat.base;
        if (mat.albedo>=0) {
            const auto& name=set.textures.at(mat.albedo).name;
            const auto m=std::ranges::find(paintTable,name,&flood::Return::name);
            if (m==paintTable.end()) throw std::runtime_error("Missing tile mean for "+name);
            paint*=m->colour;
        }
        const auto world=[&](const engine::render::Vertex& v){return vec3(node.world*glm::vec4(v.position,1));};
        for (unsigned off=d.firstIndex;off<d.firstIndex+d.indexCount;off+=3) {
            const auto& a=set.vertices[set.indices[off]];
            const auto& b=set.vertices[set.indices[off+1]];
            const auto& c=set.vertices[set.indices[off+2]];
            const auto rho=paint*vec3(a.color+b.color+c.color)/3.f;
            triangles.push_back({world(a),world(b),world(c),rho,tintEmitters?mat.emissive*rho:mat.emissive});
        }
    }
    return triangles;
}

template<class Store> void specular(const Tracer& tracer, vec3 camera, Store store) {
    const vec3 eye(camera.x,camera.y,-camera.z);
    unsigned j=0;
    auto cube=engine::materials::captureEnvironment(eye,[&](vec3 p,vec3 d) {
        return tracer.radiance(p,d,j++%transport::paths);
    },grid::reflectionSize,grid::reflectionSize/2,flood::side,transport::paths);
    for (unsigned k=0;k<std::size(flood::levels);++k)
        for (unsigned y=0;y<flood::face;++y)
            for (unsigned x=0;x<flood::face;++x) {
                auto src=flood::ibl::channel(flood::side,flood::levels[k],1+x,1+y);
                store(k,x,y,cube.rgba16f.data()+src);
            }
}
} // namespace hmh::gi::bake
