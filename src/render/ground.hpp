#pragma once
#include "gi/grids.hpp"
#include "mobs.hpp"
#include "gi/tide.hpp"
#include "gi/neon.hpp"
#include "world/paris.hpp"
#include "world/streaming.hpp"
#include "temple-config.hpp"
#include <engine/animation/import.hpp>
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace hmh {
// The renderer publishes transforms for invisible nodes even off screen.
// Reserve leading instance slots for non-drawing contact volumes before
// importing the actors. A scale of (half length, radius, radius) describes
// a horizontal capsule. Equal scales describe a sphere.
class GroundLight {
    using Scene = engine::render::Scene;
    using Draw = engine::render::Draw;
    using V = glm::vec3;
    struct Source {
        unsigned node;
        float half, radius, lift;
    };
    std::vector<Source> rigid, district, coast, inland, pier, ice;
    void pierContact(unsigned i,const std::string& name) {
        using enum neva::Hazard;
        for(unsigned j=0;j<neva::gates.size();++j) {
            if(name!="Gate-"+std::to_string(j)) continue;
            const auto& g=neva::gates[j];
            if(g.hazard==banner || g.hazard==canopy) continue;
            const auto r=float(g.hazard==ball ? neva::ball : g.halfDepth/2);
            pier.push_back({i,g.hazard==ball ? r : float(g.halfWidth),r,g.hazard==ball ? 0.f : r});
        }
    }
    void bushContacts(const Scene& scene,const world::Passage& passage) {
        using namespace australia;
        // The first two give the shader the actual seeded fire openings.
        // The last wake is clear before any of these slots are reused.
        for(const auto type:{Hazard::fire,Hazard::stone,Hazard::log}) {
            for(unsigned k=0;k<gates.size();++k) {
                const auto& g=gates[k];
                if(g.hazard!=type) continue;
                const auto label="Gate-"+std::to_string(k);
                unsigned i=0;
                while(i<scene.nodes.size() && (!passage.bush(i) || scene.nodes[i].name!=label)) ++i;
                if(i==scene.nodes.size()) throw std::runtime_error("Missing creek contact");
                const bool round=type==Hazard::stone;
                const auto r=float(round ? stoneRadius : g.halfDepth/2);
                inland.push_back({i,float(g.halfWidth),r,round ? 0.f : r});
            }
        }
        if(inland.size()+members>rigid.size()) throw std::runtime_error("No room for feet");
    }
    // The wet film reads the Tokyo poses after the contact volumes.
    // A second set follows for the sea. Neither uses bits in the mask.
    // Keep the actual world objects free to use any material or LOD.
    std::vector<unsigned> lamps;
    unsigned cityLights=0;
    void streetLights(const Scene& scene,const world::Passage& passage) {
        const auto locate=[&](const std::string& name,bool beach=false) {
            for(unsigned i=0;i<scene.nodes.size();++i)
                if((beach ? passage.beach(i) : passage.city(i)) && scene.nodes[i].name==name) return i;
            throw std::runtime_error("Missing wet reflection source "+name);
        };
        lamps={locate("Train-0"),locate("Bell-0")};
        for(auto type:{tokyo::Hazard::whisker,tokyo::Hazard::wake}) {
            const auto it=std::ranges::find(tokyo::gates,type,&tokyo::Gate::hazard);
            lamps.push_back(locate("Gate-"+std::to_string(it-tokyo::gates.begin())));
        }
        // Non-drawing poses following the four lamps. Walkers writes
        // their course time and first hip, including the yield on impact.
        lamps.insert(lamps.end(),gi::neon::streams,UINT32_MAX);
        cityLights=unsigned(lamps.size());
        if(passage.five()) for(auto entry:gi::tide::mirrors)
            lamps.push_back(locate(entry.node,true));
    }
    const Source& source(const Scene& scene,unsigned i) const {
        // During the dissolve only the nearer source in a shared
        // slot can touch the runner. The previous set has passed.
        if(i<inland.size() && scene.nodes[inland[i].node].visible) return inland[i];
        if(i<ice.size() && scene.nodes[ice[i].node].visible) return ice[i];
        if(i<pier.size() && scene.nodes[pier[i].node].visible) return pier[i];
        if(i<coast.size() && scene.nodes[coast[i].node].visible) {
            const auto& next=coast[i];
            if(i>=district.size() || !scene.nodes[district[i].node].visible ||
               std::abs(scene.nodes[next.node].local[3].z)<
               std::abs(scene.nodes[district[i].node].local[3].z)) return next;
        }
        if(i<district.size() && scene.nodes[district[i].node].visible) return district[i];
        return rigid[i];
    }
    void streetContact(unsigned node,tokyo::Hazard kind) {
        using enum tokyo::Hazard;
        constexpr auto half=float(tokyo::caseSpan/2), r=float(tokyo::caseDepth/2);
        constexpr auto mid=float(tokyo::caseRise/2), depth=float(tokyo::bandDepth/4);
        if(kind==arcade) {
            // Three overlapping capsules run along the long axis as
            // the block falls. Their centres follow its support frame.
            for(float y:{r,mid,2*mid-r}) district.push_back({node,half,r,y});
        } else if(kind==vend) district.push_back({node,half,r,r});
        else if(kind==cans) district.push_back({node,float(tokyo::street/2),depth,depth});
        // The grounded shoe strip is evaluated directly in wetStreet.
    }
    // Heel, midfoot and toe on each shoe. Group in the rest pose.
    std::array<std::vector<unsigned>, 6> soles;

  public:
    unsigned count() const { return unsigned(rigid.size() + soles.size()); }
    unsigned seaStart() const { return count()+cityLights; }
    unsigned firstCrossing() const { return seaStart()-gi::neon::streams; }
    unsigned lights() const { return unsigned(lamps.size()); }
    void prepare(Scene& scene, const quay::Paris& set, const world::Passage* passage=nullptr) {
        using namespace quay;
        for (auto [node, id] : set.props) {
            if (!scene.nodes[node].name.starts_with("Pass-"))
                continue;
            switch (crossings[id].prop) {
            case Prop::barrel:
                rigid.push_back({node, barrelLength / 2, float(barrelRadius), 0});
                break;
            case Prop::keg:
                rigid.push_back({node, kegLength / 2, float(kegRadius), 0});
                break;
            case Prop::piano:
                rigid.push_back({node, caseWidth / 2, caseDepth / 2, caseDepth / 2});
                break;
            case Prop::girder:
                break; // Always above the near field.
            }
        }
        for (unsigned i=0;i<scene.nodes.size();++i) {
            const auto& name=scene.nodes[i].name;
            if (!name.starts_with("Gate-")) continue;
            if (passage && passage->bush(i)) continue;
            if (passage && passage->onIce(i)) {
                for(unsigned j=0;j<polar::gates.size();++j) {
                    if(name!="Gate-"+std::to_string(j)) continue;
                    const auto& g=polar::gates[j];
                    if(!g.x) continue;
                    const auto r=float(g.halfDepth/2);
                    ice.push_back({i,float(g.halfWidth),r,r});
                }
                continue;
            }
            if (passage && passage->onNeva(i)) {
                pierContact(i,name);
                continue;
            }
            if (passage && passage->beach(i)) {
                for(unsigned j=0;j<miami::gates.size();++j) {
                    if(name!="Gate-"+std::to_string(j)) continue;
                    const auto& g=miami::gates[j];
                    if(g.hazard==miami::Hazard::banner || g.hazard==miami::Hazard::breaker) continue;
                    const auto radius=float(g.halfDepth/2);
                    coast.push_back({i,float(g.halfWidth),radius,radius});
                }
                continue;
            }
            if (passage && passage->city(i)) {
                for(unsigned j=0;j<tokyo::gates.size();++j)
                    if(name=="Gate-"+std::to_string(j)) streetContact(i,tokyo::gates[j].hazard);
                continue;
            }
            if (passage && passage->sand(i)) {
                for(unsigned j=0;j<sahara::gates.size();++j)
                    if(sahara::gates[j].hazard==sahara::Hazard::tumble && name=="Gate-"+std::to_string(j))
                        rigid.push_back({i,float(sahara::stoneRadius),float(sahara::stoneRadius),0});
                continue;
            }
            for (unsigned j=0;j<temple::gates.size();++j)
                if (temple::gates[j].trap==temple::Trap::boulder && name=="Gate-"+std::to_string(j))
                    rigid.push_back({i,float(temple::stoneRadius),float(temple::stoneRadius),0});
        }
        // Paris and the chamber have both left the shot before Tokyo
        // arrives. Reuse those slots, keeping the two sides of the last
        // dissolve and both shoe contacts active at the same time.
        for(unsigned i=0;i<district.size();++i)
            if(i>=rigid.size() || passage->sand(rigid[i].node))
                throw std::runtime_error("Overlapping contact volumes");
        // The per-chunk mask makes a round trip through a shader float.
        if (ice.size()>rigid.size() || pier.size()>rigid.size() || coast.size()>rigid.size() || count() > std::numeric_limits<float>::digits)
            throw std::runtime_error("Too many moving contacts");
        if(passage && passage->four()) streetLights(scene,*passage);
        if(passage && passage->six()) bushContacts(scene,*passage);
        Draw slot = scene.draws.at(0);
        const auto slots=count()+lights();
        scene.draws.insert(scene.draws.begin(),slots,slot);
        for (unsigned i = 0; i < slots; ++i) {
            scene.draws[i].node = unsigned(scene.nodes.size());
            scene.nodes.push_back({.name = i<count() ? "Ground contact" : "Reflected lamp", .visible = false});
        }
    }

    void bind(const Scene& scene, const engine::animation::Actor& actor) {
        std::vector<unsigned> ids;
        for (unsigned j = actor.firstDraw; j < actor.firstDraw + actor.drawCount; ++j) {
            auto& d = scene.draws[j];
            if (scene.materials[d.material].name != "Rubber")
                continue;
            ids.insert(ids.end(), scene.indices.begin() + d.firstIndex,
                       scene.indices.begin() + d.firstIndex + d.indexCount);
        }
        if (ids.empty())
            throw std::runtime_error("No shoe soles");
        std::ranges::sort(ids);
        ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
        auto z = [&](unsigned i) { return scene.vertices[i].position.z; };
        auto [low, high] = std::ranges::minmax(ids, {}, z);
        if (!(z(high) > z(low)))
            throw std::runtime_error("Flat sole extent");
        for (auto i : ids) {
            unsigned group = std::min(2u, unsigned(3 * (z(i) - z(low)) / (z(high) - z(low))));
            soles[group + 3 * (scene.vertices[i].position.x > 0)].push_back(i);
        }
        for (const auto& part : soles)
            if (part.empty())
                throw std::runtime_error("Incomplete sole");
    }

    void update(Scene& scene, const glm::mat4& world,const Mobs* mobs=nullptr) const {
        unsigned i = 0;
        auto set = [&](V p, float half, float radius) {
            auto& m = scene.nodes[scene.draws[i++].node].local;
            m[0].x = half;
            m[1].y = m[2].z = radius;
            m[3] = glm::vec4(p, 1);
        };
        for (unsigned k=0;k<rigid.size();++k) {
            if(mobs && k>=inland.size() && k<inland.size()+australia::members) {
                V feet;
                float half,radius;
                if(mobs->contact(scene,k-unsigned(inland.size()),feet,half,radius)) {
                    set(feet,half,radius);
                    continue;
                }
                if(!inland.empty() && scene.nodes[inland.front().node].visible) {
                    // No mob remains at the last bough. Empty contacts
                    // must not inherit a hidden rock from an earlier set.
                    set(V(0),0,0);
                    continue;
                }
            }
            const auto& r=source(scene,k);
            const auto& m=scene.nodes[r.node].local;
            // Other bodies keep a world-up lift even while rolling.
            const bool block=k<district.size() && r.node==district[k].node;
            const V offset=block ? V(m[1])*r.lift : V(0,r.lift,0);
            set(V(m[3])+offset,r.half,r.radius);
        }
        for (const auto& part : soles) {
            V lo(std::numeric_limits<float>::max()), hi = -lo;
            for (auto id : part) {
                V p = world * glm::vec4(scene.vertices[id].position, 1);
                lo = glm::min(lo, p);
                hi = glm::max(hi, p);
            }
            const float radius = (hi.x - lo.x) / 2;
            auto p = (lo + hi) * .5f;
            p.y = lo.y + radius;
            set(p, radius, radius);
        }
        // Passage has already posed each root in the floating origin.
        for(const auto lamp:lamps) {
            if(lamp!=UINT32_MAX) scene.nodes[scene.draws[i].node].local=scene.nodes[lamp].local;
            ++i;
        }
    }

    unsigned mask(const Scene& scene, const Draw& draw) const {
        const auto& placement = scene.nodes[draw.node].world;
        // The curved landing changes the projected depth of a chunk.
        const V depth{placement[0].z,placement[1].z,placement[2].z};
        const auto mid=placement[3].z+glm::dot(depth,(draw.minimum+draw.maximum)*.5f);
        const auto half=glm::dot(glm::abs(depth),(draw.maximum-draw.minimum)*.5f);
        const float z0=mid-half, z1=mid+half;
        unsigned bits = 0;
        for (unsigned i = 0; i < count(); ++i) {
            const bool feet=!inland.empty() && scene.nodes[inland.front().node].visible &&
                            i>=inland.size() && i<inland.size()+australia::members;
            if(!feet && i<rigid.size() && !scene.nodes[source(scene,i).node].visible) continue;
            const auto& m = scene.nodes[scene.draws[i].node].world;
            if(m[1].y<=0) continue;
            const float reach = m[1].y + gi::grid::stepMetres;
            if (m[3].y <= reach + gi::grid::start.y && m[3].z >= z0 - reach && m[3].z <= z1 + reach)
                bits |= 1u << i;
        }
        return bits;
    }
};
} // namespace hmh
