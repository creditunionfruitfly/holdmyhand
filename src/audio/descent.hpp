#pragma once
#include "spatial.hpp"
#include "flight-blocking.hpp"
#include <cmath>
#include <stdexcept>

namespace hmh::audio::descent {
using namespace hmh::flight;
constexpr double release=(start+end)/2;
constexpr double seal=(dock+orbit)/2;
constexpr double heat=(entry+clouds)/2;
constexpr bool internal(Sound sound) {
    return sound>=Sound::airlock && sound<=Sound::shunt;
}
constexpr bool closed(double m) { return m>=seal && m<entry; }

inline void schedule(std::vector<Cue>& list,run::Route lastStage) {
    using enum Sound;
    using run::Race;
    if(lastStage<run::Route::sky) return;
    const auto post=[&](Sound id,double m,double lead,double db,unsigned index=Race::boundaries.back()) {
        // Spot the transient in course space. Once played, the clip and
        // reverb stay in absolute sample time even if Chaos changes tier.
        const double at=flight::finishFrame/config::hz+(m-last)/config::takeSpeed-
                        lead*(1+run::rules::speedup);
        if(!(at>0 && at*rate<flightLength)) throw std::logic_error("Cue outside the flight");
        list.push_back({id,Anchor::obstacle,unsigned(std::lround(at*rate)),gain(db),float(config::link),index});
    };
    post(lift,release,spot::lift,level::lift);
    if(lastStage>=run::Route::station) {
        post(opening,dock,spot::opening,level::opening);
        post(airlock,seal,spot::airlock,level::airlock);
        // One breath through each successive pair of station bays.
        for(unsigned i=0;i<second;i+=2)
            post(cabin,gates[first+i].metres,0,level::cabin);
        post(cabin,seal,0,level::cabin);
    }
    if(lastStage==run::Route::returnDive) {
        post(shield,heat,spot::shield,level::shield);
        post(brake,acting::brake,spot::brake,level::brake);
        post(turnaround,acting::brake,0,level::turnaround);
        post(sole,acting::plant,0,level::sole);
        post(homecoming,acting::plant,0,level::homecoming);
    }
    struct Spot { Sound id; double time,db; };
    constexpr Spot effects[]{
        {wingdrop,spot::wingdrop,level::wingdrop}, {partner,spot::partner,level::partner},
        {cord,spot::cord,level::cord}, {streamer,spot::streamer,level::streamer},
        {canister,spot::canister,level::canister}, {boom,spot::boom,level::boom},
        {hatch,spot::hatch,level::hatch}, {spar,spot::spar,level::spar},
        {pressure,spot::pressure,level::pressure}, {panel,spot::panel,level::panel}
    };
    static_assert(std::size(effects)==1+unsigned(Hazard::panel));
    const auto finish=Race::boundaries[unsigned(lastStage)+1];
    for(unsigned i=Race::sky;i<finish;++i) {
        const auto& g=gates[i-Race::sky];
        const auto& s=effects[unsigned(g.hazard)];
        post(s.id,g.metres,s.time,s.db,i);
    }
}

// In the air use true course coordinates. Inside the pressure shell the
// corresponding side of the cabin carries each warning straight to the ear.
// There is no speed-of-sound delay or exterior Doppler through the hull.
inline vec3 position(const run::Race& race,const Cue& cue,vec3 ear) {
    constexpr auto hand=float(config::link);
    if(cue.sound==Sound::sole) return {ear.x,0,ear.z-hand};
    if(cue.crossing>=run::Race::boundaries.back()) return ear-vec3(0,0,hand);
    const auto& g=gates.at(cue.crossing-run::Race::sky);
    const auto x=float(race.lateral(cue.crossing));
    if(internal(cue.sound)) {
        const auto y=g.x ? 0.f : g.signal.cue==run::Cue::jump ? -hand : hand;
        return ear+vec3(x,y,-hand);
    }
    const auto y=g.hazard==Hazard::drop ? motion::freight :
                 g.hazard==Hazard::flyer ? motion::chest :
                 g.hazard==Hazard::tow ? motion::low : underside;
    return {x,float(y),-float(g.metres)};
}
} // namespace hmh::audio::descent
