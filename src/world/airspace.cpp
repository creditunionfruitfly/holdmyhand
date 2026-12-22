#include "airspace.hpp"
#include "flight-blocking.hpp"
#include "core/course.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <charconv>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace hmh::world {
namespace r=engine::render;
namespace {
using namespace flight;
using namespace flight::motion;
constexpr auto tau=std::numbers::pi*2;
constexpr glm::dvec3 x{1,0,0},y{0,1,0},z{0,0,1};
constexpr double altitude(const Gate& g) {
    if(!g.x) return g.signal.cue==run::Cue::jump ? low : underside;
    return g.hazard==Hazard::drop ? freight : g.hazard==Hazard::flyer ? chest : eye;
}
double smooth(double a,double b,double t) { return glm::smoothstep(a,b,t); }
unsigned parse(std::string_view key) {
    unsigned i{};
    const auto stop=key.data()+key.size();
    const auto [p,ec]=std::from_chars(key.data(),stop,i);
    if(ec!=std::errc{} || p!=stop) throw std::runtime_error("Invalid flight root");
    return i;
}
}

void Airspace::prepare(r::Scene& scene,unsigned offset) {
    if(ready()) throw std::logic_error("Already in flight");
    std::vector<Rig> result;
    result.reserve(scene.nodes.size());
    std::array<unsigned,gates.size()> pieces{};
    constexpr std::pair<std::string_view,Part> groups[]={
        {"Cradle",Part::spine},{"Collar",Part::hull},{"Rail",Part::hull},{"Drum",Part::hull},
        {"Frame",Part::hull},{"Dish",Part::hull},{"Service",Part::hull},{"Ear",Part::hull},
        {"Crown",Part::crown},{"Bearing",Part::bearing},{"Wing",Part::wing},
        {"Iris",Part::iris},{"Shuttle",Part::shuttle},{"Compass",Part::compass},
        {"Lift",Part::cargo},{"Mask",Part::helmet},{"GloveL",Part::gloveL},{"GloveR",Part::gloveR},
        {"BootL",Part::bootL},{"BootR",Part::bootR},{"Flake",Part::foil}};
    for(auto& node:scene.nodes) {
        std::string_view name=node.name;
        const auto dash=name.find('-');
        const auto group=std::ranges::find(groups,name.substr(0,dash),[](auto& item){return item.first;});
        if(node.parent>=0 || dash==name.npos || group==std::end(groups))
            throw std::runtime_error("Unknown airborne fixture");
        const unsigned i=parse(name.substr(dash+1));
        const auto kind=group->second;
        const auto point=glm::dvec3(node.local[3]);
        auto leg=kind<Part::iris ? Leg::station : (-point.z<orbit ? Leg::ascent : Leg::returnDive);
        auto& rig=result.emplace_back(Rig{node.local,kind,leg,i});
        if(kind>=Part::cargo) {
            const auto& g=gates.at(i);
            const auto bit=1u<<(unsigned(kind)-unsigned(Part::cargo));
            if(pieces[i]&bit) throw std::runtime_error("Duplicate flight attachment");
            pieces[i]|=bit;
            const auto local=point-glm::dvec3(g.x,altitude(g),-g.metres);
            if(glm::length(local)>(kind==Part::cargo ? tolerance : config::link))
                throw std::runtime_error("Misplaced flight attachment");
            rig.base[3]=glm::vec4(glm::vec3(local),1);
            rig.leg=i<first ? Leg::ascent : i<first+second ? Leg::station : Leg::returnDive;
        }
        node.visible=false;
    }
    constexpr auto tabs=1u<<(unsigned(Part::foil)-unsigned(Part::cargo));
    for(unsigned i=0;i<gates.size();++i) {
        const auto k=gates[i].hazard;
        const auto mask=k==Hazard::flyer ? tabs-1 : (k==Hazard::vent || k==Hazard::panel) ? tabs+1 : 1u;
        if(pieces[i]!=mask) throw std::runtime_error("Incomplete flight rig");
    }
    firstNode=offset;
    rigs=std::move(result);
}

// Scale a distant silhouette about its own joint as it clears the mist.
// Cull only after its full sweep has passed the eye. The long diagonal
// service cradle spans the whole station.
bool Airspace::stage(glm::dmat4& a,const Rig& rig,double m,double t) {
    a=glm::dmat4(rig.base);
    a[3].z+=m;
    if(rig.part!=Part::spine && a[3].z>tail) return false;
    const auto i=rig.index;
    const auto sign=i%2 ? -1. : 1.;
    const auto delta=glm::radians(phase*i);
    if(rig.leg==Leg::station) {
        const auto clock=t-dock/config::takeSpeed;
        if(rig.part==Part::crown || rig.part==Part::bearing) {
            const auto rate=rig.part==Part::crown ? crown : -bearing;
            a=glm::rotate(a,glm::radians(rate)*sign*clock,z);
        } else if(rig.part==Part::wing)
            a=glm::rotate(a,glm::radians(wing)*std::sin(clock*tau/solar+delta),y);
        return true;
    }
    if(-a[3].z>=glimpse) return false;
    const auto amount=1-smooth(resolve,glimpse,-a[3].z);
    if(amount<=tolerance/config::link) return false;
    a=glm::scale(a,glm::dvec3(amount));
    if(rig.part==Part::iris) {
        // The pressure front catches the fabric. Move its centre onto
        // the first collar before peeling the cloth off the metal.
        a[3].z-=(firstCollar+rig.base[3].z)*smooth(dock-resolve,dock,m);
        a=glm::rotate(a,glm::radians(crown)*(m-dock)/config::takeSpeed,z);
        return true;
    }
    const auto w=t*tau/drift+delta;
    a[3].x+=swing*std::sin(w);
    a[3].y+=lift*std::cos(w);
    if(rig.part==Part::compass) a=glm::rotate(a,sign*t*tau/complete,z);
    else a=glm::rotate(a,glm::radians(carve)*std::sin(w),z);
    return true;
}

// Frame is the interpolated course clock, including slow motion and
// rewind. Nothing here influences the fixed-step result of a crossing.
bool Airspace::approach(glm::dmat4& a,const Rig& rig,const run::Race& race,double frame,double m) {
    const auto i=rig.index;
    const auto& g=gates[i];
    const auto d=g.metres-m;
    if(d>=appear || d< -peel) return false;
    const auto size=1-smooth(formed,appear,d);
    if(size<=tolerance/config::link) return false;
    const auto lane=race.lateral(run::Race::sky+i);
    const auto w=frame*tau/(config::hz*period)+glm::radians(phase*i);
    const auto wind=std::sin(w);
    const auto brake=smooth(yieldEnd,yieldStart,d);
    const auto bend=smooth(line,formed,d);
    const auto& contact=race.now.mark(run::Race::sky+i);
    const auto hit=contact.result==run::Result::hit ?
        smooth(0,run::rules::front,(frame-contact.frame)*config::takeSpeed/config::hz) : 0.;
    const auto leave=smooth(config::link,peel,-d);
    const auto draw=std::copysign(1.,lane);
    const auto open=fork*bend+config::link*(hit+leave);
    glm::dvec3 p(lane,altitude(g),-d);
    if(g.x) {
        p.x+=draw*(open+clearance*(1-brake));
        p.y+=brake*swing*std::cos(w)/2;
    } else p.y+=(g.signal.cue==run::Cue::jump ? -open : open);
    a=glm::translate(glm::dmat4(1),p);
    const auto spin=g.hazard==Hazard::panel ? tumble : g.x ? bank : flutter;
    a=glm::rotate(a,glm::radians(spin)*brake*wind,z);
    if(g.x) a=glm::rotate(a,glm::radians(sweep)*brake*std::cos(w),y);
    a=glm::scale(a,glm::dvec3(size))*glm::dmat4(rig.base);
    const auto side=rig.part==Part::gloveR || rig.part==Part::bootR ? 1. : -1.;
    if(rig.part==Part::helmet) a=glm::rotate(a,glm::radians(nod)*draw*std::sin(w/2),y);
    else if(rig.part==Part::gloveL || rig.part==Part::gloveR)
        a=glm::rotate(a,glm::radians(flap)*side*std::cos(w),z);
    else if(rig.part==Part::bootL || rig.part==Part::bootR)
        a=glm::rotate(a,glm::radians(sweep)*side*wind,x);
    else if(rig.part==Part::foil) {
        a=glm::translate(a,z*(depth/2+brake*clearance));
        a=glm::rotate(a,w*release,z);
    }
    return true;
}

void Airspace::place(r::Scene& scene,const run::Race& race,double frame) const {
    const auto m=distanceAt(frame);
    for(unsigned i=0;i<rigs.size();++i) {
        const auto& rig=rigs[i];
        auto& node=scene.nodes[firstNode+i];
        node.visible=rig.leg==Leg::ascent ? m>=start && m<orbit :
            rig.leg==Leg::station ? m>=dock && m<clouds : m>=entry && m<acting::plant;
        if(!node.visible) continue;
        glm::dmat4 local(1);
        node.visible=rig.part>=Part::cargo ? approach(local,rig,race,frame,m)
                                           : stage(local,rig,m,frame/config::hz);
        if(node.visible) node.local=glm::mat4(local);
    }
}
} // namespace hmh::world
