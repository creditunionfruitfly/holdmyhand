#pragma once
#include "spatial.hpp"
#include "world/streaming.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace hmh::audio::creek {
inline constexpr auto halfway=(australia::start+australia::end)/2;
inline void schedule(std::vector<Cue>& list) {
    using namespace australia;
    // Output clips play at their recorded speed. Give the longest
    // build-ups enough lead even at the fastest course tempo.
    constexpr auto tempo=1+run::rules::speedup;
    constexpr auto nearField=config::link*spot::propLinks;
    constexpr auto count=unsigned(gates.size());
    const auto post=[&](Sound sound,unsigned gate,double frame,double lead,double db,double radius,
                        unsigned sub=0) {
        const double seconds=frame/config::hz-tempo*lead;
        if(!(seconds>=0 && seconds*rate<creekLength))
            throw std::logic_error("Sound outside Ember Creek");
        list.push_back({sound,Anchor::obstacle,unsigned(std::lround(seconds*rate)),
                        gain(db),float(radius),run::Race::creek+gate,sub});
    };
    const auto at=[](double d){return finishFrame+(d-last)*config::hz/config::takeSpeed;};
    post(Sound::wirewind,count,at(halfway),spot::open,level::wirewind,temple::bay);
    for(unsigned k=0;k<std::size(pumps);++k) {
        const auto& hub=pumps[k];
        if(hub.metres<last)
            post(Sound::pump,count,at(hub.metres),spot::piston,level::pump,temple::bay,k);
    }
    unsigned group=0;
    static_assert(std::size(level::bound)==unsigned(Sound::bound3)-unsigned(Sound::bound0)+1);
    static_assert(std::ranges::all_of(contacts,[](auto m) {return m.coat<std::size(level::bound);}));
    for(unsigned i=0;i<count;++i) {
        const auto& gate=gates[i];
        switch(gate.hazard) {
        case Hazard::stone:
            post(Sound::ironstone,i,gate.frame,spot::rock,level::ironstone,nearField);
            break;
        case Hazard::log:
            post(Sound::fallen,i,gate.frame,spot::trunk,level::fallen,nearField);
            break;
        case Hazard::bough:
            post(Sound::leaves,i,gate.frame,spot::branch,level::leaves,config::link*spot::beamLinks);
            break;
        case Hazard::fire:
            post(Sound::blaze,i,gate.frame,spot::blaze,level::blaze,nearField);
            post(Sound::cinders,i,gate.frame,spot::cinders,level::cinders,nearField);
            break;
        case Hazard::mob: {
            const auto first=gate.frame-ready*gate.signal.frames-landing;
            for(unsigned k=0;k<std::size(contacts);++k) {
                const auto& mark=contacts[k];
                if(mark.group!=group) continue;
                const auto id=Sound(unsigned(Sound::bound0)+mark.coat);
                post(id,i,first+mark.tick,0,level::bound[mark.coat],nearField,k);
            }
            ++group;
            break;
        }
        }
    }
}

inline vec3 position(const run::Race& race,const Cue& cue,double frame,double metres) {
    using namespace australia;
    if(cue.sound==Sound::wirewind) return {0,float(config::eyeHeight),-float(halfway)};
    if(cue.sound==Sound::pump) {
        const auto& hub=pumps[cue.flight];
        return {float(hub.x),float(hub.y),-float(hub.metres)};
    }
    const auto i=cue.crossing-run::Race::creek;
    if(cue.sound>=Sound::bound0 && cue.sound<=Sound::bound3) {
        const auto& mark=contacts[cue.flight];
        const auto& gate=gates[i];
        const auto x=race.lateral(cue.crossing);
        // The rig travels along model -Z. The runner can mirror the
        // crossing laterally, leaving each animal's depth unchanged.
        const double across=x-std::copysign(1.,x)*mark.across;
        const double depth=gate.metres+std::copysign(1.,gate.x)*mark.ahead;
        return {float(across),0,-float(depth)};
    }
    vec3 p=world::Passage::creek(race,i,frame)[3];
    p.z-=float(metres);
    if(cue.sound==Sound::blaze || cue.sound==Sound::cinders) {
        p.y=float(config::link);
        if(cue.sound==Sound::cinders) p.x=-std::copysign(float(flameSpan+bandDepth/2),p.x);
    }
    return p;
}
} // namespace hmh::audio::creek
