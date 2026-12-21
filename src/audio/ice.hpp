#pragma once
#include "spatial.hpp"
#include "world/shelf.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace hmh::audio::ice {
inline constexpr auto halfway=(polar::start+polar::end)/2;
inline void schedule(std::vector<Cue>& list) {
    using namespace polar;
    constexpr auto lane=config::link*spot::propLinks;
    constexpr auto high=config::link*spot::beamLinks;
    constexpr auto count=unsigned(gates.size());
    const auto post=[&](Sound sound,unsigned gate,double station,double lead,double db,double radius) {
        const auto at=finishFrame/config::hz+(station-last)/config::takeSpeed-(1+run::rules::speedup)*lead;
        if(!(at>=0 && at*rate<shelfLength)) throw std::logic_error("Sound outside Blue Passage");
        list.push_back({sound,Anchor::obstacle,unsigned(std::lround(at*rate)),gain(db),
                        float(radius),run::Race::shelf+gate});
    };
    // An answering pair on the rock shelf. Neither is part of the gate list.
    post(Sound::glacier,count,halfway,spot::glacier,level::glacier,temple::bay);
    post(Sound::gentoo0,count,gates.front().metres-config::link,spot::gentoo[0],level::gentoo[0],-pose::ledgeX);
    post(Sound::gentoo1,count,pose::ledgeZ-config::link,spot::gentoo[1],level::gentoo[1],-pose::ledgeX);
    // The break, entry and wash each have their own acoustic path.
    post(Sound::cleave,count,breakAt,spot::cleave,level::cleave,-pose::splitX);
    post(Sound::plunge,count,impact,spot::plunge,level::plunge,-pose::splitX);
    post(Sound::runup,count,crack,spot::runup,level::runup,pose::width);
    unsigned fan=0;
    static_assert(std::ranges::count(gates,Hazard::powder,&Gate::hazard)==std::size(level::powder));
    for(unsigned i=0;i<count;++i) {
        const auto& g=gates[i];
        const double at=g.metres;
        switch(g.hazard) {
        case Hazard::slot: post(Sound::melt,i,at,spot::melt,level::melt,lane); break;
        case Hazard::blade:
        case Hazard::column: post(Sound::spine,i,at,spot::spine,level::spine,lane); break;
        case Hazard::arch: post(Sound::vault,i,at,spot::vault,level::vault,high); break;
        case Hazard::powder:
            post(fan ? Sound::powder1 : Sound::powder0,i,at-pose::lead,0,level::powder[fan],pose::width);
            ++fan;
            break;
        case Hazard::fracture: break; // wave already spotted
        }
    }
}

inline vec3 position(const run::Race& race,const Cue& cue,double metres) {
    using namespace polar;
    // Use the same levelled observer and rotating basis as the render.
    const auto place=[](double station,double side,double altitude)->glm::dvec3 {
        const world::ShelfFrame f(station);
        return f.centre+glm::dvec3(side*std::cos(f.heading),altitude,-side*std::sin(f.heading));
    };
    const auto hear=[&](glm::dvec3 point) {
        const auto p=world::ShelfFrame(metres).view()*glm::dvec4(point,1);
        return vec3(p.x,p.y,p.z-metres);
    };
    const auto bay=place(pose::splitZ,pose::splitX,water);
    switch(cue.sound) {
    case Sound::glacier: return hear(place(halfway,0,config::eyeHeight));
    case Sound::gentoo0:
    case Sound::gentoo1: return hear(place(pose::ledgeZ,pose::ledgeX,pose::ledgeHeight));
    case Sound::cleave: return hear(bay+glm::dvec3(0,pose::keel,0));
    case Sound::plunge: return hear(bay);
    case Sound::runup:
        return hear(glm::mix(bay,world::ShelfFrame(crack).centre,
            std::clamp((metres-impact)/(crack-impact),0.,1.)));
    default: break;
    }
    const auto& g=gates.at(cue.crossing-run::Race::shelf);
    const double x=race.lateral(cue.crossing);
    double h=g.hazard==Hazard::slot ? water : g.hazard==Hazard::arch ? config::eyeHeight : pose::lip;
    if(g.hazard!=Hazard::powder) return hear(place(g.metres,x,h));
    // Match the leading bank in IceShelf::descent, including mirrored seeds.
    const auto t=std::clamp((metres-g.metres+pose::lead)/(pose::lead-pose::settle),0.,1.);
    const auto side=std::lerp(std::copysign(pose::across,x),x,t*t*(2-t));
    return hear(place(g.metres,side,h+pose::height*(1-t*t)));
}
} // namespace hmh::audio::ice
