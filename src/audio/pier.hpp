#pragma once
#include "spatial.hpp"
#include "world/river.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace hmh::audio::pier {
inline constexpr auto halfway=(neva::start+neva::end)/2;
inline void schedule(std::vector<Cue>& list) {
    using namespace neva;
    constexpr auto lane=config::link*spot::propLinks;
    constexpr auto overhead=config::link*spot::beamLinks;
    constexpr auto tempo=1+run::rules::speedup;
    constexpr auto count=unsigned(gates.size());
    const auto post=[&](Sound sound,unsigned gate,double station,double lead,double db,double radius) {
        const auto at=finishFrame/config::hz+(station-last)/config::takeSpeed-tempo*lead;
        if(!(at>=0 && at*rate<pierLength)) throw std::logic_error("Sound outside White Night");
        list.push_back({sound,Anchor::obstacle,unsigned(std::lround(at*rate)),gain(db),
                        float(radius),run::Race::pier+gate});
    };
    post(Sound::riverside,count,halfway,spot::open,level::riverside,temple::bay);
    post(Sound::streak,count,streak,0,level::streak,span);
    post(Sound::asteroid,count,impact,0,level::asteroid,span);
    post(Sound::whitewater,count,crest,spot::crest,level::whitewater,span);
    unsigned shutter=0;
    static_assert(std::ranges::count(gates,Hazard::tripod,&Gate::hazard)==std::size(level::lens));
    for(unsigned i=0;i<count;++i) {
        const auto& gate=gates[i];
        const double at=gate.metres;
        switch(gate.hazard) {
        case Hazard::tripod:
            post(shutter ? Sound::lens1 : Sound::lens0,i,at,spot::shutter,level::lens[shutter],lane);
            ++shutter;
            break;
        case Hazard::casework: post(Sound::caster,i,at,spot::caster,level::caster,lane); break;
        case Hazard::banner: post(Sound::silk,i,at,spot::fabricPass,level::silk,overhead); break;
        case Hazard::ball:
            post(Sound::paw,i,world::Copper::releaseAt(),spot::paw,level::paw,opening);
            for(double d:{toss,skip,0.}) post(Sound::bronze,i,at-d,0,level::bronze,lane);
            post(Sound::plop,i,world::Copper::splashAt(),0,level::plop,road);
            break;
        case Hazard::bitts: post(Sound::cleat,i,at,spot::cleat,level::cleat,lane); break;
        case Hazard::canopy: post(Sound::tent,i,at,spot::fabricPass,level::tent,overhead); break;
        case Hazard::hawser: post(Sound::line,i,at,spot::strain,level::line,lane); break;
        case Hazard::fenders: post(Sound::buoy,i,at,spot::fender,level::buoy,lane); break;
        case Hazard::hinge: post(Sound::hinge,i,at,spot::hinge,level::hinge,lane); break;
        }
    }
}

// Rotate the incident direction with the shore. The listener uses the
// unrolled course for velocity, so return the point to that frame.
inline vec3 position(const run::Race& race,const Cue& cue,double metres) {
    using namespace neva;
    const auto hear=[&](glm::dvec3 point) {
        auto p=world::PierFrame(metres).view()*glm::dvec4(point,1);
        return vec3(p.x,p.y,p.z-metres);
    };
    const glm::dvec3 strike{hitX,water,-hitY};
    switch(cue.sound) {
    case Sound::riverside: return {0,float(config::eyeHeight),-float(halfway)};
    case Sound::paw: return hear(world::Copper::point(world::Copper::releaseAt()));
    case Sound::bronze: return hear(world::Copper::point(metres));
    case Sound::plop: return hear(world::Copper::point(world::Copper::splashAt()));
    case Sound::streak:
        return hear(strike+glm::dvec3(0,rock,0)+glm::dvec3(dx,dz,-dy)*
                    std::clamp((impact-metres)/(impact-streak),0.,1.));
    case Sound::asteroid: return hear(strike);
    case Sound::whitewater:
        return hear(glm::mix(strike,world::PierFrame(crest).centre,
                             std::clamp((metres-impact)/(crest-impact),0.,1.)));
    default: break;
    }
    const auto& gate=gates.at(cue.crossing-run::Race::pier);
    const world::PierFrame pivot(gate.metres);
    const auto u=race.lateral(cue.crossing);
    const auto height=gate.hazard==Hazard::tripod ? tripodSpan :
        gate.hazard==Hazard::banner || gate.hazard==Hazard::canopy ? underside : sole;
    return hear(pivot.centre+glm::dvec3(u*std::cos(pivot.heading),height,-u*std::sin(pivot.heading)));
}
} // namespace hmh::audio::pier
