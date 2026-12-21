#pragma once
#include "core/course.hpp"
#include "world/streaming.hpp"
#include <engine/animation/import.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <numbers>
#include <limits>
#include <stdexcept>

namespace hmh {
class Mobs {
    using Scene=engine::render::Scene;
    static constexpr std::array files{"mob-east.rig","mob-west.rig"};
    static_assert(std::ranges::count(australia::gates,australia::Hazard::mob,&australia::Gate::hazard)==files.size());

    struct Group {
        engine::animation::Actor actor;
        engine::animation::Player player;
        unsigned gate{};
        std::array<std::vector<unsigned>,australia::members> soles;
        void paws() {
            const auto& rig=actor.rig;
            unsigned k=0;
            for(const auto& bone:rig.bones) {
                if(!bone.name.ends_with(".FootL")) continue;
                auto& part=soles.at(k++);
                const auto stem=bone.name.substr(0,bone.name.size()-1);
                for(unsigned i=0;i<rig.influences.size();++i) {
                    const auto& weights=rig.influences[i];
                    auto j=std::ranges::max_element(weights.weights)-weights.weights.begin();
                    const auto id=rig.bindings[weights.bindings[j]].bone;
                    if(rig.bones[id].name.starts_with(stem)) part.push_back(actor.firstVertex+i);
                }
                if(part.empty()) throw std::runtime_error("No toes in bound");
            }
            if(k!=soles.size()) throw std::runtime_error("Incomplete mob feet");
        }
        int lead=-1;
        double push{}, last=-1, prior=-1;
        bool dirty{};

        // Turn the trailing animal into a fork in the track on a miss.
        // Reorient its first two real strides, retaining the paired toe
        // plant, flight and tail motion. Leave the other three alone.
        void escape() {
            namespace a=engine::animation;
            using namespace australia;
            auto& rig=actor.rig;
            const auto& base=rig.clips.front();
            a::Clip fork{"Break away",base.duration,{}};
            const auto& cue=gates[gate];
            const auto angle=float(-std::copysign(std::numbers::pi/2+std::atan2(mobSpan,config::link),cue.x));
            const glm::vec3 vertical(0,1,0);
            const auto turn=glm::angleAxis(angle,vertical);
            glm::vec3 origin{};
            for(const auto& track:base.tracks) {
                if(track.channel!=a::Channel::translation ||
                   !rig.bones.at(track.target).name.ends_with(".Pelvis") ||
                   std::abs(track.values.back().z)>joint) continue;
                lead=int(track.target);
                origin=glm::vec3(track.values.front());
                const auto first=std::ranges::find_if(track.values,[&](auto p){return p.z<origin.z;});
                if(first==track.values.end() || first==track.values.begin()) throw std::runtime_error("No bound");
                push=track.times[std::size_t(first-track.values.begin()-1)];
            }
            if(lead<0) throw std::runtime_error("No last animal");
            for(const auto& track:base.tracks) {
                if(track.target!=unsigned(lead) || track.channel==a::Channel::scale) continue;
                if(track.interpolation!=a::Interpolation::linear || track.values.size()!=track.times.size())
                    throw std::runtime_error("Expected sampled locomotion");
                auto& t=fork.tracks.emplace_back(track);
                for(std::size_t k=0;k<t.values.size();++k) {
                    auto& p=t.values[k];
                    if(track.channel==a::Channel::translation) {
                        auto q=turn*glm::vec3(p.x,p.y,p.z-origin.z);
                        p={q.x,q.y,q.z,0};
                    } else {
                        const auto u=glm::smoothstep(0.,double(plant),(t.times[k]-push)*config::hz);
                        auto q=glm::angleAxis(angle*float(u),vertical)*glm::quat(p.w,p.x,p.y,p.z);
                        p={q.x,q.y,q.z,q.w};
                    }
                }
            }
            rig.clips.push_back(std::move(fork));
        }

        void sample(Scene& scene,double seconds,double release=-1) {
            if(last==seconds && prior==release && !dirty) return;
            // Ease the glance out during the contact phase, before toe-off.
            const auto weight=float(glm::smoothstep(0.,double(australia::plant),release*config::hz));
            if(!player.seek(seconds) || (release>=0 &&
                   (!player.layer(0,push+release,weight,false,lead) || !player.layer(1,push+release))) ||
               !actor.skin(scene,player,true)) throw std::runtime_error("Cannot pose crossing");
            scene.deform.record(actor.firstVertex,unsigned(actor.rig.vertices.size()));
            dirty=last!=seconds || prior!=release;
            last=seconds;
            prior=release;
        }
    };
    std::array<Group,files.size()> groups;
public:
    Mobs()=default;
    Mobs(const Mobs&)=delete;
    Mobs& operator=(const Mobs&)=delete;

    void load(Scene& scene,const std::filesystem::path& directory) {
        using namespace australia;
        auto it=std::ranges::find(scene.materials,"Ember Coat",&engine::render::Material::name);
        if(it==scene.materials.end() || it->albedo<0 || it->normal<0 || it->orm<0)
            throw std::runtime_error("Missing fur maps");
        const auto coat=*it;
        unsigned i=0;
        for(unsigned k=0;k<gates.size();++k) {
            if(gates[k].hazard!=Hazard::mob) continue;
            auto& group=groups.at(i);
            group.gate=k;
            group.actor=engine::animation::appendActor(scene,directory/files[i]);
            auto& actor=group.actor;
            auto& rig=actor.rig;
            if(rig.clips.size()!=1 || rig.clip("Bound "+std::to_string(i))!=0 ||
               std::abs(rig.clips.front().duration*config::hz-landing-hold)>joint)
                throw std::runtime_error("Unexpected mob take");
            group.paws();
            group.escape();
            if(!group.player.bind(rig) || !group.player.play(0,false)) throw std::runtime_error("Unbound mob");
            auto& node=scene.nodes[actor.node];
            node.name=rig.clips.front().name;
            node.visible=false;
            bool found=false;
            for(unsigned j=0;j<actor.drawCount;++j) {
                auto& m=scene.materials.at(scene.draws.at(actor.firstDraw+j).material);
                m.doubleSided=true;
                if(m.name!="Mob Fur") continue;
                m.albedo=coat.albedo;
                m.normal=coat.normal;
                m.orm=coat.orm;
                found=true;
            }
            if(!found) throw std::runtime_error("No fur");
            group.sample(scene,0);
            group.sample(scene,0);
            ++i;
        }
    }

    void place(Scene& scene,const run::Race& race,double frame) {
        using namespace australia;
        const auto metres=distanceAt(frame);
        for(auto& group:groups) {
            auto& node=scene.nodes[group.actor.node];
            const auto& gate=gates[group.gate];
            node.visible=metres>=start && metres<=gate.metres+config::link+gate.halfDepth;
            if(!node.visible) continue;
            const auto land=gate.frame-ready*gate.signal.frames;
            const auto seconds=std::clamp((landing+frame-land)/config::hz,0.,double(group.actor.rig.clips.front().duration));
            const auto i=run::Race::creek+group.gate;
            const auto& mark=race.now.mark(i);
            const auto release=mark.result==run::Result::hit && frame>mark.frame ? (frame-mark.frame)/config::hz : -1.;
            group.sample(scene,seconds,release);
            const auto x=race.lateral(i);
            auto m=glm::translate(glm::mat4(1),glm::vec3(x,0,metres-gate.metres));
            m=glm::rotate(m,float(std::copysign(std::numbers::pi/2,x)),glm::vec3(0,1,0));
            if(x*gate.x<0) m[0]=-m[0];
            node.local=m;
        }
    }
    // One contact volume per pair of synchronised rear feet. Use the
    // nearer active crossing. The group behind has left the local pass.
    bool contact(const Scene& scene,unsigned member,glm::vec3& p,float& half,float& radius) const {
        for(const auto& group:groups) {
            const auto& node=scene.nodes[group.actor.node];
            if(!node.visible) continue;
            glm::vec3 lo(std::numeric_limits<float>::max()),hi=-lo;
            for(auto i:group.soles.at(member)) {
                const glm::vec3 point=node.local*glm::vec4(scene.vertices[i].position,1);
                lo=glm::min(lo,point);
                hi=glm::max(hi,point);
            }
            radius=(hi.z-lo.z)/2;
            half=std::max(radius,(hi.x-lo.x)/2);
            p=(lo+hi)*.5f;
            p.y=lo.y+radius;
            return true;
        }
        return false;
    }
    bool contains(unsigned node) const {
        return std::ranges::any_of(groups,[&](auto& g){return node==g.actor.node;});
    }
};
} // namespace hmh
