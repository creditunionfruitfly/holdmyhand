#pragma once
#include "night-config.hpp"
#include <engine/render/scene.hpp>
#include <algorithm>
#include <string_view>
#include <vector>

namespace hmh::gi::night {
// Architectural spill is a material return. Use the same site-specific
// colour on the tracer's triangles and the live draw. The front and back
// of the lifting bridge are different surfaces of the same moving node.
inline glm::vec3 accent(std::string_view root,std::string_view finish) {
    const bool moving=root.starts_with("Leaf-");
    const bool deck=moving || root.starts_with("Span-");
    const bool pier=root.starts_with("Seat-") || root.starts_with("FixedSeat-");
    if(finish=="Lamp") return amber;
    if(finish=="Pane") return honey;
    if(finish=="Pearl") return deck ? truss : pale;
    if(finish=="Core" && moving) return beacon;
    if(deck) {
        if(finish=="Enamel" || finish=="Metal") return moving ? upright : arch;
        if(finish=="Stone" || finish=="Rose") return blade;
    }
    if((pier || root.starts_with("Abut-")) && finish=="Rose") return plinth;
    if(root.starts_with("Skyline-") && (finish=="Gilt" || finish=="Stucco")) return bell;
    if(root.starts_with("Rostrum-")) return rust;
    if(root.starts_with("Portico-") || root.starts_with("Pavilion-") ||
       root.starts_with("Exchange-") || root.starts_with("Frieze-") ||
       root.starts_with("Relief-") || root.starts_with("Palace-")) {
        if(finish!="Glass" && finish!="Metal") return port;
    }
    return {};
}

inline void illuminate(engine::render::Scene& scene) {
    struct Copy { unsigned source,id; glm::vec3 colour; };
    std::vector<Copy> copies;
    for(auto& d:scene.draws) {
        const auto name=std::string_view(scene.materials.at(d.material).name);
        if(!name.starts_with("Neva ")) continue;
        const auto glow=accent(scene.nodes.at(d.node).name,name.substr(5));
        if(glow==glm::vec3(0)) continue;
        const auto it=std::ranges::find_if(copies,[&](const auto& copy) {
            return copy.source==d.material && copy.colour==glow;
        });
        if(it==copies.end()) {
            auto mat=scene.materials[d.material];
            if(name=="Neva Core") mat.name="Neva Beacon";
            mat.emissive=glow;
            auto id=unsigned(scene.materials.size());
            copies.push_back({d.material,id,glow});
            scene.materials.push_back(std::move(mat));
            d.material=id;
        } else d.material=it->id;
    }
}
} // namespace hmh::gi::night
