#include "palette.hpp"
#include "programs.hpp"
#include "gi/roofline.hpp"
#include <string_view>

namespace hmh::paint {
namespace {
Program program(std::string_view name) {
    if(name.starts_with("Polar ")) {
        if(name=="Polar Firn") return Program::firn;
        if(name=="Polar Glaze") return Program::glaze;
        if(name=="Polar Blue") return Program::blue;
        if(name=="Polar Rime") return Program::rime;
        if(name=="Polar Needle") return Program::needle;
        if(name=="Polar Fjord") return Program::fjord;
        if(name=="Polar Spume") return Program::spume;
        if(name=="Polar Plume") return Program::plume;
        return Program::polar;
    }
    if (name.starts_with("Neva ")) {
        if(name=="Neva River") return Program::channel;
        if(name=="Neva Flags" || name=="Neva Oak") return Program::quay;
        if(gi::night::receiver(name)) return Program::bank;
        if(name=="Neva Core") return Program::magma;
        if(name=="Neva Tail") return Program::comet;
        if(name=="Neva Foam" || name=="Neva Wake") return Program::froth;
        return Program::lamp;
    }
    if (gi::ember::receiver(name)) return Program::inland;
    if (name=="Ember Wick") return Program::wick;
    if (name=="Mob Fur") return Program::fur;
    if (gi::tide::receiver(name)) return Program::seafront;
    if (name=="Tide Sea") return Program::ocean;
    if (name=="Tide Foam") return Program::spindrift;
    if (name == "Rain Rain") return Program::wet;
    if (name == "Rain Paint") return Program::stripe;
    if (name == "Rain Scale") return Program::fluke;
    if (name == "Rain Screen" || name == "Rain Tube" || name == "Rain Office" || name == "Rain Ray")
        return Program::neon;
    if (name == "Salt Silk" || name == "Salt Fire" || name == "Salt Trim") return Program::sail;
    if (name == "Salt Dune") return Program::sand;
    if (name == "Salt Spring") return Program::spring;
    if (name == "Salt Mud") return Program::mud;
    if (name == "Salt Road") return Program::paving;
    if (name == "Salt Date") return Program::reed;
    if (name == "Clock Steps") return Program::paving;
    if (name == "Clock Canal") return Program::canal;
    if (name == "Clock Spill") return Program::spill;
    if (name == "Clock Reed") return Program::reed;
    if (name == "Heavens") return Program::sky;
    if (name == "La Seine") return Program::river;
    if (name == "Canopy") return Program::canopy;
    if (name == "Glazing") return Program::glazing;
    if (name == "Setts" || name == "Pavers") return Program::paving;
    if (name == "portrait") return Program::face;
    if (name.starts_with("palm-")) return Program::hand;
    if (name.starts_with("forearm-")) return Program::forearm;
    if (name == "Iris") return Program::iris;
    if (name == "Globe") return Program::eye;
    if (name == "Tearline") return Program::tear;
    if (name == "Enamel") return Program::enamel;
    if (name == "Tongue") return Program::tongue;
    if (name == "Mouth" || name == "Gingiva") return Program::mouth;
    if (name == "Sandy blonde") return Program::groom;
    if (name == "Upper lashes") return Program::lash;
    if (name.starts_with("Runner") && name.contains("chambray")) return Program::chambray;
    if (name.starts_with("Runner") && name.contains("indigo")) return Program::indigo;
    if (name.starts_with("Poplin")) return Program::poplin;
    if (name.starts_with("Runner") || name == "Twill") return Program::fabric;
    return Program::ordinary;
}
} // namespace

Brush::Brush(const r::Scene& scene, unsigned index, bool single, const GroundLight* ground,
             const world::Passage* passage, bool airborne) {
    const auto& draw=scene.draws[index];
    const auto& mat=scene.materials[draw.material];
    const auto kind=program(mat.name);
    unsigned set=0;
    if (passage) {
        const auto node=draw.node;
        set=kind==Program::sky || index>=scene.deform.firstDraw ? 3u :
            passage->incoming(node) ? 2u : passage->sand(node) ? 0u : 1u;
        if(passage->three()) set+=4;
        const bool walker=index>=scene.deform.firstDraw && mat.name.starts_with("Cross ");
        if(passage->four()) set=passage->city(node) || walker ? 8u : 8u+set;
        const bool roo=index>=scene.deform.firstDraw && mat.name.starts_with("Mob ");
        if(passage->five()) {
            set=passage->beach(node) ? 16u : 16u+set;
            if(!walker && !roo && index>=scene.deform.firstDraw)
                light=kind==Program::hand || kind==Program::forearm ||
                             kind==Program::chambray ? Light::grip : Light::face;
        }
        if(passage->six()) set=passage->bush(node) || roo ? 32u : 32u+set;
        if(passage->seven()) set=passage->onNeva(node) ? 64u : 64u+set;
        if(passage->eight()) set=passage->onIce(node) ? 128u : 128u+set;
    }
    // The canopy, hull and sky are cut by the same angular front.
    // Preserve the ordinary character codes in the low bits.
    if(airborne) {
        if(mat.name==gi::arc::backdrop || mat.name==gi::arc::town::district ||
           mat.name==gi::arc::town::landmark) {
            set=256;
            light=Light::constant;
            tag=mat.name==gi::arc::town::district ? 1.f : mat.name==gi::arc::town::landmark ? 2.f : 0.f;
        }
        if(passage && passage->air().contains(draw.node)) {
            set=passage->air().station(draw.node) ? 258u : 257u;
            // The shader consumes this material tag before its BRDF.
            light=Light::constant;
            tag=mat.name=="Flight Sail" ? 1.f :
                mat.name=="Flight Visor" ? 2.f : mat.name=="Flight Amber" ? 3.f :
                mat.name=="Flight Cell" ? 4.f : mat.name=="Flight Foil" ? 5.f : 0.f;
        }
        set+=512;
    }
    shader = float(kind)/256 + float(single) + 2*set;
    // Positive W means unlit. On a lit receiver its negative range
    // selects the nearby contact volumes for this chunk.
    receiver=ground && (kind==Program::paving || kind==Program::mud || kind==Program::quay ||
                         kind==Program::firn || kind==Program::glaze ||
                         (kind==Program::seafront && mat.name=="Tide Pavers") ||
                         (kind==Program::inland && mat.name=="Ember Clay") ||
                         kind==Program::wet || kind==Program::stripe);
    // The film supplies its own specular term. Reuse its unused
    // anisotropy channel to address the four moving reflections.
    if (ground && ground->lights() && (kind==Program::wet || kind==Program::stripe)) {
        light=Light::constant;
        tag=float(ground->count());
    }
    if (ground && kind==Program::ocean) {
        light=Light::constant;
        tag=float(ground->seaStart());
    }
    // Static occlusion is already traced in the atlas. Keep the local
    // depth pass for moving props, both actors and the groom.
    if (index < scene.deform.firstDraw) {
        const auto& name = scene.nodes[draw.node].name;
        shadow = (airborne && passage && passage->air().moving(draw.node)) ||
                 name.starts_with("Pass-") || name.starts_with("Line-") || name.starts_with("Gate-") ||
                 name.starts_with("Streamer-") || name.starts_with("March-") ||
                 name.starts_with("Boat-") || name.starts_with("Flag-") || name.starts_with("Pump-") ||
                 name.starts_with("Tumble-") || name.starts_with("Bank-") ||
                 name.starts_with("Bird-") || name.starts_with("Look-") ||
                 name.starts_with("Camera-") || name.starts_with("Paw-") ||
                 name.starts_with("Foot-") || name.starts_with("Bell-") ||
                 name.starts_with("Spine-") || name.starts_with("Fin-") || name.starts_with("Fluke-");
    }
}

void Palette::prepare(const Review& review,bool single) {
    const auto& scene=review.stage.scene;
    const auto* contacts=review.paris ? &review.ground : nullptr;
    const auto* passage=review.journey ? &review.passage : nullptr;
    ground.clear();
    air.clear();
    ground.reserve(scene.draws.size());
    if(review.finale) air.reserve(scene.draws.size());
    for(unsigned i=0;i<scene.draws.size();++i) {
        ground.emplace_back(scene,i,single,contacts,passage,false);
        if(review.finale) air.emplace_back(scene,i,single,contacts,passage,true);
    }
}
} // namespace hmh::paint
