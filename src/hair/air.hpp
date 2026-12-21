#pragma once
#include "config.hpp"
#include "run/race.hpp"
#include "groom.hpp"
#include "temple-config.hpp"
#include "sahara-config.hpp"
#include "tokyo-config.hpp"
#include "miami-config.hpp"
#include "australia-config.hpp"
#include "neva-config.hpp"
#include <glm/common.hpp>
#include <algorithm>
#include <cmath>

namespace hmh::hair {
// Local velocity in the figure's axes. Model +X goes to screen left.
// Sample at Her position along the lock, ahead of the trailing camera.
// Mirror the grip independently of the masonry and its alternating falls.
inline glm::vec3 spill(double metres) {
    using namespace temple;
    const auto z = metres + config::link;
    if (z <= start || (z >= galleryBegin && z < galleryEnd)) return {};
    const auto row = (z - (start - config::chunkMetres)) / bay;
    const auto index = unsigned(row);
    const bool right = (index + 1) % banks == 0;
    if (!right && index % banks != 0) return {};
    // A smooth lobe with zero velocity and slope at each jamb. No
    // history resets on crossing the facade or entering the gallery.
    const auto radius = std::abs(2 * (row - index) - 1);
    const auto amount = glm::smoothstep(start, end, z) * (1 - glm::smoothstep(0., 1., radius));
    return glm::vec3(right ? 1.f : -1.f, -cfg::downdraft, 0) * (float(amount) * cfg::crosswind);
}
// The airborne pigment blows to screen right. Take a lateral sample
// at Her station and carry the existing fall through the dissolve.
// The film and the secondary motion share the same two sail centres.
inline glm::vec3 draft(double metres,bool desert=false,bool city=false,bool coast=false,bool inland=false,bool river=false) {
    const double z=metres+config::link;
    if(!desert || z<=sahara::start) return spill(metres);
    float peak=0;
    for(const auto& gate:sahara::gates) {
        if(gate.hazard!=sahara::Hazard::squall) continue;
        float phase=float(z-gate.metres)/sahara::front;
        peak=std::max(peak,1-glm::smoothstep(0.f,1.f,std::abs(phase)));
    }
    const float wind=glm::mix(cfg::crosswind*cfg::flow,sahara::sandWind,peak);
    const glm::vec3 stream(-wind,0,0);
    if(city && z>=tokyo::start) {
        // A pressure pulse follows the passing nose along the right wall.
        const auto gust=1-glm::smoothstep(0.,tokyo::pitch,std::abs(z-tokyo::lead)*(1+tokyo::ratio));
        const glm::vec3 street(tokyo::rainWind*(1+float(gust)),0,0);
        if(coast && z>=miami::start) {
            // Onshore in model coordinates. The wake arriving at the
            // runner briefly doubles the pressure, as at the express.
            double crest=0;
            for(const auto& g:miami::gates)
                if(g.hazard==miami::Hazard::breaker)
                    crest=std::max(crest,1-glm::smoothstep(0.,miami::runup,std::abs(z-g.metres)));
            const glm::vec3 breeze(float(miami::crosswind*(1+crest)),0,0);
            if(inland && z>australia::start) {
                double lift=0;
                for(const auto& g:australia::gates)
                    if(g.hazard==australia::Hazard::fire)
                        lift=std::max(lift,1-glm::smoothstep(0.,australia::reach,std::abs(z-g.metres)));
                const glm::vec3 inlandWind(float(-australia::crosswind),float(australia::updraft*lift),0);
                if(river && z>neva::start) {
                    // Crosswind off the river and a soft updraft as the
                    // leading edge of the wash passes the floating hinge.
                    const double fall=1-glm::smoothstep(0.,neva::spill,std::abs(z-neva::crest));
                    const glm::vec3 quay(float(-neva::crosswind*(1+fall)),float(neva::updraft*fall),0);
                    return glm::mix(inlandWind,quay,float(glm::smoothstep(neva::start,neva::end,z)));
                }
                return glm::mix(breeze,inlandWind,float(glm::smoothstep(australia::start,australia::end,z)));
            }
            return glm::mix(street,breeze,float(glm::smoothstep(miami::start,miami::end,z)));
        }
        return glm::mix(stream,street,float(glm::smoothstep(tokyo::start,tokyo::end,z)));
    }
    if(z>=sahara::end) return stream;
    return glm::mix(spill(metres),stream,float(glm::smoothstep(sahara::start,sahara::end,z)));
}

// Sample gusts at the leading runner. The fast crosswind in the open
// falls away on the descent. Each powder tongue arrives from its seeded
// bank, while the pressure wave at the final crack always comes from left.
inline glm::vec3 draft(double metres,const run::Race& race) {
    const auto quay=draft(metres,race.desert,race.city,race.coast,race.inland,race.river);
    const double z=metres+config::link;
    if(!race.ice || z<=polar::start) return quay;
    using namespace polar;
    const double cave=glm::smoothstep(entry,deep,z)-glm::smoothstep(climb,mouth,z);
    const auto wash=1-glm::smoothstep(0.,pose::spread,std::abs(z-crack));
    double lateral=-crosswind*(1+wash),lift=wash;
    for(unsigned i=0;i<gates.size();++i) {
        const auto& g=gates[i];
        if(g.hazard!=Hazard::powder) continue;
        const auto d=z-g.metres;
        const auto gust=glm::smoothstep(-pose::lead,-pose::settle,d)*
                        (1-glm::smoothstep(0.,pose::settle,d));
        // Retain wake through contact, then settle behind the tongue.
        lateral=glm::mix(lateral,std::copysign(crosswind,race.lateral(run::Race::shelf+i)),gust);
        lift+=gust;
    }
    const glm::vec3 shelf(float(lateral*(1-cave)),float(updraft*lift),0);
    const auto current=glm::mix(quay,shelf,float(glm::smoothstep(start,end,z)));
    if (race.destination<run::Route::sky || metres<=flight::start) return current;
    // The camera and the strand simulation share the lead actor's axes.
    // In free fall the relative flow comes up the back. In the closed
    // cabin cancel the gravity term and forward drag of Guides::step.
    const auto pass=[metres](double a,double b){return float(glm::smoothstep(a,b,metres));};
    const float dive=pass(flight::start,flight::end);
    const float pod=pass(flight::dock,flight::orbit)-pass(flight::entry,flight::clouds);
    const float down=pass(flight::flare,flight::acting::upright);
    const float travel=float(config::takeSpeed*race.now.speed())*cfg::flow;
    const float free=cfg::gravity/cfg::airDrag;
    const float side=float(race.now.tether.her.x/config::dodgeMetres);
    const auto air=glm::vec3(-side*cfg::crosswind,free,-travel);
    const auto cabin=glm::vec3(0,free,travel);
    return glm::mix(current,glm::mix(air,cabin,pod),dive)*(1-down);
}
} // namespace hmh::hair
