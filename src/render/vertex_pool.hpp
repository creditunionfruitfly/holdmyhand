#pragma once
#include <engine/render/scene.hpp>
#include <functional>
#include <stdexcept>
#include <string_view>

namespace hmh {
// Share only complete, byte-identical static vertices. Apply after every
// per-vertex light bake and before any animated ranges are appended. The
// scene uses global indices, so triangles, nodes, draw order and material
// seams need no changes. Mutable vertices can never alias these entries.
inline void shareStageVertices(engine::render::Scene& scene) {
    auto& v=scene.vertices;
    if (scene.deform.firstVertex!=UINT32_MAX || v.size()>=UINT32_MAX)
        throw std::logic_error("Expected the static stage before the cast");
    if (v.empty()) return;
    const auto bytes=[](const engine::render::Vertex& vertex) {
        return std::string_view(reinterpret_cast<const char*>(&vertex),sizeof vertex);
    };
    // A short chain of indices per bucket avoids a heap allocation per
    // vertex. Hash collisions never decide equality or the output order.
    std::vector<std::uint32_t> buckets(v.size(),UINT32_MAX),next(v.size()),remap(v.size());
    std::uint32_t count=0;
    for (std::uint32_t i=0;i<v.size();++i) {
        const auto key=bytes(v[i]);
        auto& first=buckets[std::hash<std::string_view>{}(key)%buckets.size()];
        auto id=first;
        while (id!=UINT32_MAX && bytes(v[id])!=key) id=next[id];
        if (id==UINT32_MAX) {
            id=count++;
            if (id!=i) v[id]=v[i];
            next[id]=first;
            first=id;
        }
        remap[i]=id;
    }
    for (auto& id:scene.indices) id=remap.at(id);
    v.resize(count);
}
} // namespace hmh
