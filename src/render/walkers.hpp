#pragma once
#include "core/course.hpp"
#include "world/streaming.hpp"
#include <engine/animation/import.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace hmh {
// The rig holds its pose for the last second. Reach that hold at the
// same point in the warning as the original planted contact marker.
class Walkers {
    using Scene=engine::render::Scene;
    static constexpr std::array files{"scramble-red.rig","scramble-gold.rig"};
    static_assert(std::ranges::count(tokyo::gates,tokyo::Hazard::crowd,&tokyo::Gate::hazard)==files.size());
    struct Line {
        engine::animation::Actor actor;
        engine::animation::Player player;
        unsigned gate{};
        double last=-1;
        bool moving{};
        void sample(Scene& scene,double seconds) {
            // Re-publish a stop once to zero the previous pose channel.
            if(last==seconds && !moving) return;
            if(!player.seek(seconds) || !actor.skin(scene,player,true))
                throw std::runtime_error("Cannot pose crossing");
            scene.deform.record(actor.firstVertex,unsigned(actor.rig.vertices.size()));
            moving=last!=seconds;
            last=seconds;
        }
    };
    std::array<Line,files.size()> lines;
public:
    Walkers()=default;
    Walkers(const Walkers&)=delete;
    Walkers& operator=(const Walkers&)=delete;

    static void removeProxies(Scene& scene,const world::Passage& passage) {
        // Retain the gate transform for the warning and ground contact.
        std::erase_if(scene.draws,[&](const auto& draw) {
            if(!passage.city(draw.node)) return false;
            const auto& label=scene.nodes[draw.node].name;
            if(label.starts_with("March-") || label.starts_with("Foot-")) return true;
            if(label.starts_with("Gate-")) {
                for(unsigned i=0;i<tokyo::gates.size();++i)
                    if(tokyo::gates[i].hazard==tokyo::Hazard::crowd && label=="Gate-"+std::to_string(i))
                        return true;
            }
            return false;
        });
    }

    void load(Scene& scene,const std::filesystem::path& directory) {
        unsigned i=0;
        for(unsigned k=0;k<tokyo::gates.size();++k) {
            if(tokyo::gates[k].hazard!=tokyo::Hazard::crowd) continue;
            auto& line=lines.at(i);
            line.gate=k;
            line.actor=engine::animation::appendActor(scene,directory/files[i]);
            auto& rig=line.actor.rig;
            if(rig.clips.size()!=1 || rig.clip("Cross "+std::to_string(i))!=0 ||
               !line.player.bind(rig) || !line.player.play(0,false))
                throw std::runtime_error("Unexpected scramble take");
            auto& node=scene.nodes[line.actor.node];
            node.name=rig.clips.front().name;
            node.visible=false;
            // Prime both position channels before the first visible frame.
            line.sample(scene,0);
            line.sample(scene,0);
            ++i;
        }
    }

    void place(Scene& scene,const run::Race& race,double frame) {
        for(auto& line:lines) {
            auto& node=scene.nodes[line.actor.node];
            const auto& gate=tokyo::gates[line.gate];
            const auto d=distanceAt(frame);
            node.visible=d>=tokyo::start && d<=gate.metres+config::link+gate.halfDepth;
            if(!node.visible) continue;
            const double duration=line.actor.rig.clips.front().duration;
            const double plant=gate.frame-(1-tokyo::brace)*gate.signal.frames;
            const double t=std::clamp(duration-1+(frame-plant)/config::hz,0.,duration);
            line.sample(scene,t);
            auto m=world::Passage::street(race,line.gate,frame);
            // The feet supply all approach motion. Retain the side,
            // floating origin and release on a hit from the actual gate.
            if(frame<plant) m[3].x=float(race.lateral(run::Race::streets+line.gate));
            if(m[3].x*gate.x<0) m[0]=-m[0]; // keep the glance toward the player
            node.local=m;
        }
    }

    unsigned firstVertex() const { return lines.front().actor.firstVertex; }
};
} // namespace hmh
